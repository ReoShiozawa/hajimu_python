#define PACKAGE_VERSION "0.3.2"
#ifndef _WIN32
#include <dlfcn.h>
#endif
#define Py_LIMITED_API 0x030A0000
#include <Python.h>
#include "common.hpp"
#include <filesystem>

// Stable ABIの関数だけを解決し、最初に選んだランタイムをプロセス終了まで維持する。
struct Runtime {
#ifdef _WIN32
    HMODULE handle=nullptr;
    bool load(const string& file){
        handle=LoadLibraryExW(filesystem::u8path(file).c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        return handle!=nullptr;
    }
    auto symbol(const char* name){return GetProcAddress(handle,name);}
#else
    void* handle=nullptr;
    bool load(const string& file){
        handle=dlopen(file.c_str(),RTLD_NOW|RTLD_GLOBAL);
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
        resolve(ListType,"PyList_Type");
        resolve(TupleType,"PyTuple_Type");
        resolve(DictType,"PyDict_Type");
        resolve(BoolType,"PyBool_Type");
        resolve(LongType,"PyLong_Type");
        resolve(FloatType,"PyFloat_Type");
        string ver=Py_GetVersion();
        check(ver.rfind("3.1",0)==0 && ver.size()>4 && ver[3]>='0' && ver[3]<='4' && ver[4]=='.',"CPython 3.10～3.14が必要です");
    }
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
static Ref owned(PyObject* p){
    if(!p){
        PyObject *type=nullptr,*value=nullptr,*tb=nullptr;
        py().PyErr_Fetch(&type,&value,&tb);
        Ref t(type),v(value),trace(tb),message(value?py().PyObject_Str(value):nullptr);
        auto detail=message?py().PyUnicode_AsUTF8AndSize(message.get(),nullptr):nullptr;
        throw runtime_error(detail?detail:"Python呼び出し失敗");
    }
    return Ref(p);
}
struct Gil {
    PyGILState_STATE state;
    Gil(){
        if(!py().Py_IsInitialized()){

            py().Py_InitializeEx(0);
            py().PyEval_SaveThread();
        }
        state=py().PyGILState_Ensure();
    }
    ~Gil(){py().PyErr_Clear();py().PyGILState_Release(state);}
};
// 位置引数とキーワード引数は一つの予算を共有する。
static Ref convert(const Value& v,int depth,int& budget){
    check(depth<32 && --budget>=0,"引数が深すぎるか100万要素を超えています");
    if(v.type==VALUE_STRING) return owned(py().PyUnicode_FromString(str(v).c_str()));
    if(v.type==VALUE_BOOL) return owned(py().PyBool_FromLong(v.boolean));
    if(v.type==VALUE_NULL){return owned(py().Py_BuildValue(""));}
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
    } else if(v.type==VALUE_STRING) hostFree(v.string.data);
}
static Value decode(PyObject* p,int depth,int& budget){
    check(depth<32 && --budget>=0,"戻り値が深すぎるか100万要素を超えています");
    if((py().PyObject_IsInstance(p,py().ListType)==1)||(py().PyObject_IsInstance(p,py().TupleType)==1)||(py().PyObject_IsInstance(p,py().DictType)==1)){
        Ref pairs;
        if(py().PyObject_IsInstance(p,py().DictType)==1){
            // 各項目を [キー, 値] の3ノードとして返す。複製する前に上限を確認する。
            auto n=py().PyDict_Size(p);
            check(n>=0 && n<=budget/3,"辞書の要素数が上限を超えています");
            pairs=owned(py().PyDict_Items(p));p=pairs.get();
        }
        auto out=hajimu_array();
        try {
            auto n=py().PySequence_Size(p);
            check(n>=0 && n<=budget,"配列長が不正です");
            for(Py_ssize_t i=0;i<n;i++)
                hajimu_array_push(&out,decode(owned(py().PySequence_GetItem(p,i)).get(),depth+1,budget));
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

static Value call(int argc,Args a){
    Gil guard;
    auto module=owned(py().PyImport_ImportModule(str(a[0]).c_str()));
    auto fn=owned(py().PyObject_GetAttrString(module.get(),str(a[1]).c_str()));
    int n=len(a[2]);
    int inputBudget=1000000;
    check(n<=inputBudget,"引数が多すぎます");
    auto args=owned(py().PyTuple_New(n));
    for(int i=0;i<n;i++) check(py().PyTuple_SetItem(args.get(),i,convert(at(a[2],i),0,inputBudget).release())==0,"引数設定失敗");
    auto kwargs=owned(py().PyDict_New());
    if(argc==4){
        check(len(a[3])<=inputBudget,"引数が多すぎます");
        for(int i=0;i<len(a[3]);i++){
            auto& pair=at(a[3],i);
            check(len(pair)==2,"キーワード引数は[名前,値]です");
            auto key=str(at(pair,0));
            check(!py().PyDict_GetItemString(kwargs.get(),key.c_str()),"引数名が重複しています");
            auto v=convert(at(pair,1),0,inputBudget);
            check(!py().PyDict_SetItemString(kwargs.get(),key.c_str(),v.get()),"引数の設定失敗");
        }
    }
    auto result=owned(py().PyObject_Call(fn.get(),args.get(),kwargs.get()));
    int budget=1000000;
    return decode(result.get(),0,budget);
}
static Value version(int,Args){Gil guard;return textValue(py().Py_GetVersion());}
PLUGIN("hajimu_python",API("呼出","call",call,3),API("名前付き呼出","call_kw",call,4),
       API("版","version",version,0))
