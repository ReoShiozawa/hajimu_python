#define PACKAGE_VERSION "0.4.0"
#ifndef _WIN32
#include <dlfcn.h>
#endif
#define Py_LIMITED_API 0x030A0000
#include <Python.h>
#include "common.hpp"
#include <filesystem>
#include <mutex>

// Stable ABIの関数だけを解決し、最初に選んだランタイムをプロセス終了まで維持する。
struct Runtime {
    string library;
#ifdef _WIN32
    HMODULE handle=nullptr;
    bool load(const string& file){
        handle=LoadLibraryExW(filesystem::u8path(file).c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if(handle) library=file;
        return handle!=nullptr;
    }
    auto symbol(const char* name){return GetProcAddress(handle,name);}
#else
    void* handle=nullptr;
    bool load(const string& file){
        handle=dlopen(file.c_str(),RTLD_NOW|RTLD_GLOBAL);
        if(handle) library=file;
        return handle!=nullptr;
    }
    void* symbol(const char* name){return dlsym(handle,name);}
#endif
    template<class T> void resolve(T& out,const char* name){
        out=reinterpret_cast<T>(symbol(name));
        check(out!=nullptr,string("CPython APIがありません: ")+name);
    }
    Runtime(){
        auto path=getenv("HAJIMU_PYTHON_LIBRARY");
        if(path && *path){
            check(filesystem::u8path(path).is_absolute() && load(path),"HAJIMU_PYTHON_LIBRARY にCPythonの共有ライブラリの絶対パスを指定してください");
        }else{
            for(int minor=14;minor>=10 && !handle;--minor){
                string v="3."+to_string(minor);
#ifdef _WIN32
                // 別アプリ同梱のDLLと標準ライブラリを混ぜない。
                vector<filesystem::path> roots;
                auto home=_wgetenv(L"PYTHONHOME");
                if(home && *home) roots.emplace_back(home);
                else if(auto paths=_wgetenv(L"PATH")){
                    wistringstream stream(paths);
                    wstring item;
                    while(getline(stream,item,L';')){
                        filesystem::path dir(item);
                        if(!dir.is_absolute()) continue;
                        roots.push_back(dir);
                        if(dir.filename()==L"bin") roots.push_back(dir.parent_path());
                    }
                }
                for(const auto& root:roots){
                    if(!root.is_absolute()) continue;
                    auto msys=root/"bin"/("libpython"+v+".dll");
                    auto regular=root/("python3"+to_string(minor)+".dll");
                    if(filesystem::is_regular_file(root/"lib"/("python"+v)/"encodings"/"__init__.py")
                       && load(msys.u8string())) break;
                    if(filesystem::is_regular_file(root/"Lib"/"encodings"/"__init__.py")
                       && load(regular.u8string())) break;
                }
#elif defined(__APPLE__)
                for(string base:{"/opt/homebrew/opt/python@","/usr/local/opt/python@"})
                    if(load(base+v+"/Frameworks/Python.framework/Versions/"+v+"/Python")) break;
#else
                load("libpython"+v+".so.1.0");
#endif
            }
        }
        check(handle!=nullptr,"CPython 3.10～3.14をインストールするかHAJIMU_PYTHON_LIBRARYを設定してください");
        resolve(Py_IncRef,"Py_IncRef");
        resolve(PyObject_SetAttrString,"PyObject_SetAttrString");
        resolve(PyObject_GetItem,"PyObject_GetItem");
        resolve(PyObject_SetItem,"PyObject_SetItem");
        resolve(PyErr_NormalizeException,"PyErr_NormalizeException");
        resolve(PyObject_CallFunctionObjArgs,"PyObject_CallFunctionObjArgs");
        resolve(PyUnicode_Join,"PyUnicode_Join");
        resolve(PyList_Insert,"PyList_Insert");
        resolve(PySequence_Contains,"PySequence_Contains");
        resolve(Py_DecRef,"Py_DecRef");
        resolve(PyErr_Fetch,"PyErr_Fetch");
        resolve(PyObject_Str,"PyObject_Str");
        resolve(PyUnicode_AsUTF8AndSize,"PyUnicode_AsUTF8AndSize");
        resolve(Py_IsInitialized,"Py_IsInitialized");
        resolve(Py_InitializeEx,"Py_InitializeEx");
        resolve(PyEval_SaveThread,"PyEval_SaveThread");
        resolve(PyGILState_Ensure,"PyGILState_Ensure");
        resolve(PyErr_Clear,"PyErr_Clear");
        resolve(PyGILState_Release,"PyGILState_Release");
        resolve(PyUnicode_FromString,"PyUnicode_FromString");
        resolve(PyBool_FromLong,"PyBool_FromLong");
        resolve(Py_BuildValue,"Py_BuildValue");
        resolve(PyList_New,"PyList_New");
        resolve(PyList_SetItem,"PyList_SetItem");
        resolve(PyLong_FromDouble,"PyLong_FromDouble");
        resolve(PyFloat_FromDouble,"PyFloat_FromDouble");
        resolve(PyObject_IsInstance,"PyObject_IsInstance");
        resolve(PyDict_Items,"PyDict_Items");
        resolve(PyDict_Size,"PyDict_Size");
        resolve(PySequence_Size,"PySequence_Size");
        resolve(PySequence_GetItem,"PySequence_GetItem");
        resolve(PyObject_IsTrue,"PyObject_IsTrue");
        resolve(PyFloat_AsDouble,"PyFloat_AsDouble");
        resolve(PyLong_AsDouble,"PyLong_AsDouble");
        resolve(PyErr_Occurred,"PyErr_Occurred");
        resolve(PyImport_ImportModule,"PyImport_ImportModule");
        resolve(PyObject_GetAttrString,"PyObject_GetAttrString");
        resolve(PyTuple_New,"PyTuple_New");
        resolve(PyTuple_SetItem,"PyTuple_SetItem");
        resolve(PyDict_New,"PyDict_New");
        resolve(PyDict_GetItemString,"PyDict_GetItemString");
        resolve(PyDict_SetItemString,"PyDict_SetItemString");
        resolve(PyObject_Call,"PyObject_Call");
        resolve(Py_GetVersion,"Py_GetVersion");
        resolve(StringType,"PyUnicode_Type");
        resolve(ListType,"PyList_Type");
        resolve(TupleType,"PyTuple_Type");
        resolve(DictType,"PyDict_Type");
        resolve(BoolType,"PyBool_Type");
        resolve(LongType,"PyLong_Type");
        resolve(FloatType,"PyFloat_Type");
        string ver=Py_GetVersion();
        check(ver.rfind("3.1",0)==0 && ver.size()>4 && ver[3]>='0' && ver[3]<='4' && ver[4]=='.',"CPython 3.10～3.14が必要です");
    }
    decltype(&::Py_IncRef) Py_IncRef;
    decltype(&::PyObject_SetAttrString) PyObject_SetAttrString;
    decltype(&::PyObject_GetItem) PyObject_GetItem;
    decltype(&::PyObject_SetItem) PyObject_SetItem;
    decltype(&::PyErr_NormalizeException) PyErr_NormalizeException;
    decltype(&::PyObject_CallFunctionObjArgs) PyObject_CallFunctionObjArgs;
    decltype(&::PyUnicode_Join) PyUnicode_Join;
    decltype(&::PyList_Insert) PyList_Insert;
    decltype(&::PySequence_Contains) PySequence_Contains;
    decltype(&::Py_DecRef) Py_DecRef;
    decltype(&::PyErr_Fetch) PyErr_Fetch;
    decltype(&::PyObject_Str) PyObject_Str;
    decltype(&::PyUnicode_AsUTF8AndSize) PyUnicode_AsUTF8AndSize;
    decltype(&::Py_IsInitialized) Py_IsInitialized;
    decltype(&::Py_InitializeEx) Py_InitializeEx;
    decltype(&::PyEval_SaveThread) PyEval_SaveThread;
    decltype(&::PyGILState_Ensure) PyGILState_Ensure;
    decltype(&::PyErr_Clear) PyErr_Clear;
    decltype(&::PyGILState_Release) PyGILState_Release;
    decltype(&::PyUnicode_FromString) PyUnicode_FromString;
    decltype(&::PyBool_FromLong) PyBool_FromLong;
    decltype(&::Py_BuildValue) Py_BuildValue;
    decltype(&::PyList_New) PyList_New;
    decltype(&::PyList_SetItem) PyList_SetItem;
    decltype(&::PyLong_FromDouble) PyLong_FromDouble;
    decltype(&::PyFloat_FromDouble) PyFloat_FromDouble;
    decltype(&::PyObject_IsInstance) PyObject_IsInstance;
    decltype(&::PyDict_Items) PyDict_Items;
    decltype(&::PyDict_Size) PyDict_Size;
    decltype(&::PySequence_Size) PySequence_Size;
    decltype(&::PySequence_GetItem) PySequence_GetItem;
    decltype(&::PyObject_IsTrue) PyObject_IsTrue;
    decltype(&::PyFloat_AsDouble) PyFloat_AsDouble;
    decltype(&::PyLong_AsDouble) PyLong_AsDouble;
    decltype(&::PyErr_Occurred) PyErr_Occurred;
    decltype(&::PyImport_ImportModule) PyImport_ImportModule;
    decltype(&::PyObject_GetAttrString) PyObject_GetAttrString;
    decltype(&::PyTuple_New) PyTuple_New;
    decltype(&::PyTuple_SetItem) PyTuple_SetItem;
    decltype(&::PyDict_New) PyDict_New;
    decltype(&::PyDict_GetItemString) PyDict_GetItemString;
    decltype(&::PyDict_SetItemString) PyDict_SetItemString;
    decltype(&::PyObject_Call) PyObject_Call;
    decltype(&::Py_GetVersion) Py_GetVersion;
    PyObject* StringType;
    PyObject* ListType;
    PyObject* TupleType;
    PyObject* DictType;
    PyObject* BoolType;
    PyObject* LongType;
    PyObject* FloatType;
};
static Runtime& py(){ static Runtime runtime;return runtime; }
struct Drop {void operator()(PyObject* p) const {if(p) py().Py_DecRef(p);}};
using Ref=unique_ptr<PyObject,Drop>;
struct ExceptionInfo {string type,message,traceback;};
static thread_local ExceptionInfo lastException;

// Avoid owned() here: formatting an exception may itself raise.
static string exceptionText(PyObject* obj){
    Py_ssize_t size=0;
    auto p=obj?py().PyUnicode_AsUTF8AndSize(obj,&size):nullptr;
    if(!p){py().PyErr_Clear();return {};}
    string result(p,size);
    for(auto& c:result) if(!c) c='?';
    return result;
}
static void captureException(PyObject* type,PyObject* value,PyObject* tb){
    Ref name(py().PyObject_GetAttrString(type,"__name__"));
    lastException.type=exceptionText(name.get());
    Ref message(value?py().PyObject_Str(value):nullptr);
    lastException.message=exceptionText(message.get());
    if(!value) return;
    Ref mod(py().PyImport_ImportModule("traceback"));
    Ref fn(mod?py().PyObject_GetAttrString(mod.get(),"format_exception"):nullptr);
    Ref none(py().Py_BuildValue(""));
    Ref lines(fn && none?py().PyObject_CallFunctionObjArgs(fn.get(),type,value,
        tb?tb:none.get(),static_cast<PyObject*>(nullptr)):nullptr);
    Ref sep(py().PyUnicode_FromString(""));
    Ref joined(lines && sep?py().PyUnicode_Join(sep.get(),lines.get()):nullptr);
    lastException.traceback=exceptionText(joined.get());
}
static Ref owned(PyObject* p){
    if(!p){
        PyObject *type=nullptr,*value=nullptr,*tb=nullptr;
        py().PyErr_Fetch(&type,&value,&tb);
        if(type) py().PyErr_NormalizeException(&type,&value,&tb);
        Ref t(type),v(value),trace(tb);
        if(type) captureException(type,value,tb);
        if(!lastException.message.empty()) throw runtime_error(lastException.message);
        throw runtime_error(lastException.type.empty()?"Python呼び出し失敗":lastException.type);
    }
    return Ref(p);
}
struct Gil {
    PyGILState_STATE state;
    Gil(){
        lastException={};
        static once_flag initialized;
        call_once(initialized,[]{
            if(py().Py_IsInitialized()) return;
            py().Py_InitializeEx(0);
            py().PyEval_SaveThread();
        });
        state=py().PyGILState_Ensure();
    }
    ~Gil(){py().PyErr_Clear();py().PyGILState_Release(state);}
};
// Access only under the GIL. Never run Python destructors at plugin teardown.
static Handles<Ref>& objects(){
    static auto registry=new Handles<Ref>();
    return *registry;
}
static Ref lookup(const Value& id){
    auto p=objects().get(id).get();
    py().Py_IncRef(p);
    return Ref(p);
}
// 位置引数とキーワード引数は一つの予算を共有する。
static Ref convert(const Value& v,int depth,int& budget){
    check(depth<32 && --budget>=0,"引数が深すぎるか100万要素を超えています");
    if(v.type==VALUE_STRING) return owned(py().PyUnicode_FromString(str(v).c_str()));
    if(v.type==VALUE_BOOL) return owned(py().PyBool_FromLong(v.boolean));
    if(v.type==VALUE_NULL){return owned(py().Py_BuildValue(""));}
    if(v.type==VALUE_DICT){
        auto& d=v.dict;
        if(d.length==1 && !strcmp(d.keys[0],"$py")) return lookup(d.values[0]);
        check(d.length<=budget,"辞書が大きすぎます");
        auto dict=owned(py().PyDict_New());
        for(int i=0;i<d.length;i++){
            auto item=convert(d.values[i],depth+1,budget);
            if(py().PyDict_SetItemString(dict.get(),d.keys[i],item.get())<0) owned(nullptr);
        }
        return dict;
    }
    if(v.type==VALUE_ARRAY){
        check(len(v)<=budget,"引数の要素数が上限を超えています");
        auto list=owned(py().PyList_New(len(v)));
        for(int i=0;i<len(v);i++) check(py().PyList_SetItem(list.get(),i,convert(at(v,i),depth+1,budget).release())==0,"配列設定失敗");
        return list;
    }
    double x=num(v);
    return owned(trunc(x)==x && !(x==0 && signbit(x)) && abs(x)<9007199254740992.0?py().PyLong_FromDouble(x):py().PyFloat_FromDouble(x));
}
static void discard(Value& v){
    if(v.type==VALUE_ARRAY){
        for(int i=0;i<v.array.length;i++) discard(v.array.elements[i]);
        hostFree(v.array.elements);
    } else if(v.type==VALUE_DICT){
        for(int i=0;i<v.dict.length;i++){
            hostFree(v.dict.keys[i]);
            discard(v.dict.values[i]);
        }
        hostFree(v.dict.keys);
        hostFree(v.dict.values);
    } else if(v.type==VALUE_STRING) hostFree(v.string.data);
}
static void* allocateDict(size_t bytes){
#if defined(_WIN32) && !defined(HAJIMU_HOST_UCRT)
    return hostAllocate(bytes);
#else
    auto ptr=malloc(bytes);
    if(!ptr) throw bad_alloc();
    return ptr;
#endif
}
// Move decoded string keys and values into a host dictionary without copying.
static Value asDict(Value& pairs){
    int n=len(pairs);
    for(int i=0;i<n;i++)
        check(at(at(pairs,i),0).type==VALUE_STRING,"文字列キーが必要です");
    Value out{};
    out.type=VALUE_DICT;
    auto& d=out.dict;
    d.capacity=max(4,n);
    d.keys=static_cast<char**>(allocateDict(sizeof(char*)*d.capacity));
    try {d.values=static_cast<Value*>(allocateDict(sizeof(Value)*d.capacity));}
    catch(...){hostFree(d.keys);throw;}
    for(int i=0;i<n;i++){
        auto& pair=pairs.array.elements[i];
        d.keys[i]=pair.array.elements[0].string.data;
        d.values[i]=pair.array.elements[1];
        hostFree(pair.array.elements);
    }
    d.length=n;
    hostFree(pairs.array.elements);
    return out;
}
static Value decode(PyObject* p,int depth,int& budget,bool native=false){
    check(depth<32 && --budget>=0,"戻り値が深すぎるか100万要素を超えています");
    if((py().PyObject_IsInstance(p,py().ListType)==1)||(py().PyObject_IsInstance(p,py().TupleType)==1)||(py().PyObject_IsInstance(p,py().DictType)==1)){
        Ref pairs;
        if(py().PyObject_IsInstance(p,py().DictType)==1){
            // 各項目を [キー, 値] の3ノードとして返す。複製する前に上限を確認する。
            auto n=py().PyDict_Size(p);
            check(n>=0 && n<=budget/3,"辞書の要素数が上限を超えています");
            pairs=owned(py().PyDict_Items(p));p=pairs.get();
            if(native) for(Py_ssize_t i=0;i<n;i++){
                auto pair=owned(py().PySequence_GetItem(p,i));
                auto key=owned(py().PySequence_GetItem(pair.get(),0));
                check(py().PyObject_IsInstance(key.get(),py().StringType)==1,"文字列キーが必要です");
            }
        }
        auto out=hajimu_array();
        try {
            auto n=py().PySequence_Size(p);
            check(n>=0 && n<=budget,"配列長が不正です");
            for(Py_ssize_t i=0;i<n;i++)
                hajimu_array_push(&out,decode(owned(py().PySequence_GetItem(p,i)).get(),depth+1,budget,native));
            if(native && pairs) return asDict(out);
        } catch(...){discard(out);throw;}
        return out;
    }
    if(p==owned(py().Py_BuildValue("")).get()) return hajimu_null();
    if((py().PyObject_IsInstance(p,py().BoolType)==1)) return hajimu_bool(py().PyObject_IsTrue(p)==1);
    if((py().PyObject_IsInstance(p,py().FloatType)==1)) return hajimu_number(py().PyFloat_AsDouble(p));
    if((py().PyObject_IsInstance(p,py().LongType)==1)){
        double x=py().PyLong_AsDouble(p);
        if(!py().PyErr_Occurred() && abs(x)<9007199254740992.0) return hajimu_number(x);
        py().PyErr_Clear();
    }
    auto s=owned(py().PyObject_Str(p));
    Py_ssize_t bytes;
    auto data=py().PyUnicode_AsUTF8AndSize(s.get(),&bytes);
    check(data,"文字列に変換できません");
    return textValue(string(data,bytes));
}

enum class Target { Module, Method };
enum class Output { Legacy, Native, Keep };
static Value output(Ref result,Output mode){
    if(mode==Output::Keep) return objects().add(std::move(result));
    int budget=1000000;
    return decode(result.get(),0,budget,mode==Output::Native);
}
template<Target target,Output mode>
static Value invoke(int argc,Args a){
    Gil guard;
    auto parent=target==Target::Module ? owned(py().PyImport_ImportModule(str(a[0]).c_str())) : lookup(a[0]);
    auto fn=owned(py().PyObject_GetAttrString(parent.get(),str(a[1]).c_str()));
    int n=len(a[2]);
    int inputBudget=1000000;
    check(n<=inputBudget,"引数が多すぎます");
    auto args=owned(py().PyTuple_New(n));
    for(int i=0;i<n;i++) check(py().PyTuple_SetItem(args.get(),i,convert(at(a[2],i),0,inputBudget).release())==0,"引数設定失敗");
    auto kwargs=owned(py().PyDict_New());
    if(argc==4 && a[3].type==VALUE_DICT){
        const auto& d=a[3].dict;
        check(d.length<=inputBudget,"引数が多すぎます");
        for(int i=0;i<d.length;i++){
            auto v=convert(d.values[i],0,inputBudget);
            if(py().PyDict_SetItemString(kwargs.get(),d.keys[i],v.get())<0) owned(nullptr);
        }
    }else if(argc==4){
        check(len(a[3])<=inputBudget,"引数が多すぎます");
        for(int i=0;i<len(a[3]);i++){
            auto& pair=at(a[3],i);
            check(len(pair)==2,"キーワード引数は[名前,値]です");
            auto key=str(at(pair,0));
            check(!py().PyDict_GetItemString(kwargs.get(),key.c_str()),"引数名が重複しています");
            auto v=convert(at(pair,1),0,inputBudget);
            if(py().PyDict_SetItemString(kwargs.get(),key.c_str(),v.get())<0) owned(nullptr);
        }
    }
    return output(owned(py().PyObject_Call(fn.get(),args.get(),kwargs.get())),mode);
}
static constexpr auto call=invoke<Target::Module,Output::Legacy>;
static constexpr auto callKeep=invoke<Target::Module,Output::Keep>;
static constexpr auto method=invoke<Target::Method,Output::Native>;
static constexpr auto methodKeep=invoke<Target::Method,Output::Keep>;

static Value hold(int,Args a){
    Gil guard;
    int budget=1000000;
    return objects().add(convert(a[0],0,budget));
}
static Value value(int,Args a){
    Gil guard;
    return output(lookup(a[0]),Output::Native);
}
// Count intermediate lists too: shape (1000000, 0) has no data but many rows.
static Value toList(int,Args a){
    Gil guard;
    auto obj=lookup(a[0]);
    auto shape=owned(py().PyObject_GetAttrString(obj.get(),"shape"));
    auto rank=py().PySequence_Size(shape.get());
    if(rank<0) owned(nullptr);
    check(rank<32,"shapeが深すぎます");
    double width=1, nodes=1;
    for(Py_ssize_t i=0;i<rank;i++){
        auto dim=owned(py().PySequence_GetItem(shape.get(),i));
        auto n=py().PyLong_AsDouble(dim.get());
        if(py().PyErr_Occurred()) owned(nullptr);
        check(n>=0 && n<=9007199254740991.0,"shapeが不正です");
        width*=n;
        nodes+=width;
        check(nodes<=1000000,"配列が100万要素を超えています");
    }
    auto fn=owned(py().PyObject_GetAttrString(obj.get(),"tolist"));
    auto args=owned(py().PyTuple_New(0));
    return output(owned(py().PyObject_Call(fn.get(),args.get(),nullptr)),Output::Native);
}
static Value releaseObject(int,Args a){
    Gil guard;
    // Remove the entry before DECREF can execute user code.
    auto node=objects().objects.extract(integer(a[0]));
    check(!node.empty(),"無効なハンドルです");
    return hajimu_bool(true);
}
enum class Field { Attr, Item };
template<Field field,Output mode>
static Value readField(int,Args a){
    Gil guard;
    auto obj=lookup(a[0]);
    int budget=1000000;
    auto result=owned(field==Field::Attr
        ? py().PyObject_GetAttrString(obj.get(),str(a[1]).c_str())
        : py().PyObject_GetItem(obj.get(),convert(a[1],0,budget).get()));
    return output(std::move(result),mode);
}
template<Field field>
static Value writeField(int,Args a){
    Gil guard;
    auto obj=lookup(a[0]);
    int budget=1000000;
    auto v=convert(a[2],0,budget);
    int rc=field==Field::Attr
        ? py().PyObject_SetAttrString(obj.get(),str(a[1]).c_str(),v.get())
        : py().PyObject_SetItem(obj.get(),convert(a[1],0,budget).get(),v.get());
    if(rc<0) owned(nullptr);
    return hajimu_bool(true);
}
static constexpr auto attr=readField<Field::Attr,Output::Native>;
static constexpr auto attrKeep=readField<Field::Attr,Output::Keep>;
static constexpr auto item=readField<Field::Item,Output::Native>;
static constexpr auto itemKeep=readField<Field::Item,Output::Keep>;
static Value referenceArg(int,Args a){
    Gil guard;
    objects().get(a[0]);
    auto marker=owned(py().Py_BuildValue("{s:i}","$py",integer(a[0])));
    return output(std::move(marker),Output::Native);
}
static Value releaseAll(int,Args){
    Gil guard;
    // Detach before DECREF: finalizers may re-enter Python. Never reset next.
    map<int,Ref> retired;
    retired.swap(objects().objects);
    return hajimu_number(retired.size());
}
static Value useSitePackages(int,Args a){
    Gil guard;
    auto path=filesystem::u8path(str(a[0]));
    check(path.is_absolute() && filesystem::is_directory(path),
          "site-packages の既存ディレクトリを絶対パスで指定してください");
    path=filesystem::canonical(path);
    auto parent=path.parent_path().filename().u8string();
    string version=py().Py_GetVersion();
    auto expected="python"+version.substr(0,version.find('.',2));
    if(parent.rfind("python3.",0)==0)
        check(parent==expected,"site-packages のPython版が一致しません: "+expected);
    auto sys=owned(py().PyImport_ImportModule("sys"));
    auto paths=owned(py().PyObject_GetAttrString(sys.get(),"path"));
    auto entry=owned(py().PyUnicode_FromString(path.u8string().c_str()));
    int found=py().PySequence_Contains(paths.get(),entry.get());
    if(found<0) owned(nullptr);
    if(!found && py().PyList_Insert(paths.get(),0,entry.get())<0) owned(nullptr);
    return hajimu_bool(true);
}
static Value diagnose(int,Args){
    Gil guard;
    auto sys=owned(py().PyImport_ImportModule("sys"));
    auto info=owned(py().Py_BuildValue("{s:s,s:i}","library",py().library.c_str(),
        "handle_count",static_cast<int>(objects().objects.size())));
    for(auto key:{"version","executable","prefix","base_prefix","path","platform"}){
        auto field=owned(py().PyObject_GetAttrString(sys.get(),key));
        if(py().PyDict_SetItemString(info.get(),key,field.get())<0) owned(nullptr);
    }
    return output(std::move(info),Output::Native);
}
// This accessor must not clear either error channel or require a working CPython.
static Value exceptionInfo(int,Value*){
    if(lastException.type.empty()) return hajimu_null();
    auto pairs=hajimu_array();
    try {
        auto add=[&](const char* key,const string& value){
            auto pair=hajimu_array();
            hajimu_array_push(&pairs,pair);
            auto& row=pairs.array.elements[pairs.array.length-1];
            hajimu_array_push(&row,textValue(key));
            hajimu_array_push(&row,textValue(value));
        };
        add("type",lastException.type);
        add("message",lastException.message);
        add("traceback",lastException.traceback);
        return asDict(pairs);
    }catch(...){discard(pairs);return hajimu_null();}
}
static Value version(int,Args){Gil guard;return textValue(py().Py_GetVersion());}
PLUGIN("hajimu_python",API("呼出","call",call,3),API("名前付き呼出","call_kw",call,4),
       API("環境診断","diagnose",diagnose,0),API("サイトパッケージ指定","use_site_packages",useSitePackages,1),
       API("参照引数","ref_arg",referenceArg,1),API("一括解放","release_all",releaseAll,0),
       {"例外詳細",exceptionInfo,0,0},{"last_exception",exceptionInfo,0,0},
       API("保持","hold",hold,1),API("値","value",value,1),API("解放","release",releaseObject,1),
       API("配列化","to_list",toList,1),
       API("保持呼出","call_ref",callKeep,3),API("名前付き保持呼出","call_kw_ref",callKeep,4),
       API("メソッド","method",method,3),API("名前付きメソッド","method_kw",method,4),
       API("保持メソッド","method_ref",methodKeep,3),API("名前付き保持メソッド","method_kw_ref",methodKeep,4),
       API("属性取得","get_attr",attr,2),API("属性保持","get_attr_ref",attrKeep,2),
       API("属性設定","set_attr",writeField<Field::Attr>,3),
       API("要素取得","get_item",item,2),API("要素保持","get_item_ref",itemKeep,2),
       API("要素設定","set_item",writeField<Field::Item>,3),
       API("版","version",version,0))
