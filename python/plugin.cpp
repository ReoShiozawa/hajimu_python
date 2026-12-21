#define PACKAGE_VERSION "0.3.0"
#ifdef __linux__
#include <dlfcn.h>
#endif
#include <Python.h>
#include "common.hpp"
struct Drop {void operator()(PyObject* p) const {Py_XDECREF(p);}};
using Ref=unique_ptr<PyObject,Drop>;
static Ref owned(PyObject* p){
    if(!p){
        PyObject *type=nullptr,*value=nullptr,*tb=nullptr;
        PyErr_Fetch(&type,&value,&tb);
        Ref t(type),v(value),trace(tb),message(value?PyObject_Str(value):nullptr);
        auto detail=message?PyUnicode_AsUTF8(message.get()):nullptr;
        throw runtime_error(detail?detail:"Python呼び出し失敗");
    }
    return Ref(p);
}
struct Gil {
    PyGILState_STATE state;
    Gil(){
        if(!Py_IsInitialized()){
#ifdef __linux__
            // 拡張モジュールからもCPythonのシンボルを参照可能にする。
            Dl_info info{};
            static void* runtime=dladdr((void*)Py_InitializeEx,&info)?
                dlopen(info.dli_fname,RTLD_NOW|RTLD_GLOBAL):nullptr;
            check(runtime,"libpythonをロードできません");
#endif
            Py_InitializeEx(0);
            PyEval_SaveThread();
        }
        state=PyGILState_Ensure();
    }
    ~Gil(){PyErr_Clear();PyGILState_Release(state);}
};
static Ref convert(const Value& v,int depth){
    check(depth<32,"配列が深すぎます");
    if(v.type==VALUE_STRING) return owned(PyUnicode_FromString(str(v).c_str()));
    if(v.type==VALUE_BOOL) return owned(PyBool_FromLong(v.boolean));
    if(v.type==VALUE_NULL){Py_INCREF(Py_None);return Ref(Py_None);}
    if(v.type==VALUE_ARRAY){
        auto list=owned(PyList_New(len(v)));
        for(int i=0;i<len(v);i++) PyList_SET_ITEM(list.get(),i,convert(at(v,i),depth+1).release());
        return list;
    }
    double x=num(v);
    return owned(trunc(x)==x && abs(x)<9007199254740992.0?PyLong_FromDouble(x):PyFloat_FromDouble(x));
}
static void discard(Value& v){
    if(v.type==VALUE_ARRAY){
        for(int i=0;i<v.array.length;i++) discard(v.array.elements[i]);
        hostFree(v.array.elements);
    } else if(v.type==VALUE_STRING) hostFree(v.string.data);
}
static Value decode(PyObject* p,int depth,int& budget){
    check(depth<32 && --budget>=0,"戻り値が深すぎるか100万要素を超えています");
    if(PyList_Check(p)||PyTuple_Check(p)||PyDict_Check(p)){
        Ref pairs;
        if(PyDict_Check(p)){pairs=owned(PyDict_Items(p));p=pairs.get();}
        auto out=hajimu_array();
        try {
            auto n=PySequence_Fast_GET_SIZE(p);
            for(Py_ssize_t i=0;i<n;i++)
                hajimu_array_push(&out,decode(PySequence_Fast_GET_ITEM(p,i),depth+1,budget));
        } catch(...){discard(out);throw;}
        return out;
    }
    if(p==Py_None) return hajimu_null();
    if(PyBool_Check(p)) return hajimu_bool(p==Py_True);
    if(PyFloat_Check(p)) return hajimu_number(PyFloat_AsDouble(p));
    if(PyLong_Check(p)){
        double x=PyLong_AsDouble(p);
        if(!PyErr_Occurred() && abs(x)<9007199254740992.0) return hajimu_number(x);
        PyErr_Clear();
    }
    auto s=owned(PyObject_Str(p));
    Py_ssize_t bytes;
    auto data=PyUnicode_AsUTF8AndSize(s.get(),&bytes);
    check(data,"文字列に変換できません");
    return textValue(string(data,bytes));
}

static Value call(int argc,Args a){
    Gil guard;
    auto module=owned(PyImport_ImportModule(str(a[0]).c_str()));
    auto fn=owned(PyObject_GetAttrString(module.get(),str(a[1]).c_str()));
    int n=len(a[2]);
    auto args=owned(PyTuple_New(n));
    for(int i=0;i<n;i++) PyTuple_SET_ITEM(args.get(),i,convert(at(a[2],i),0).release());
    auto kwargs=owned(PyDict_New());
    if(argc==4){
        for(int i=0;i<len(a[3]);i++){
            auto& pair=at(a[3],i);
            check(len(pair)==2,"キーワード引数は[名前,値]です");
            auto key=str(at(pair,0));
            check(!PyDict_GetItemString(kwargs.get(),key.c_str()),"引数名が重複しています");
            auto v=convert(at(pair,1),0);
            check(!PyDict_SetItemString(kwargs.get(),key.c_str(),v.get()),"引数の設定失敗");
        }
    }
    auto result=owned(PyObject_Call(fn.get(),args.get(),kwargs.get()));
    int budget=1000000;
    return decode(result.get(),0,budget);
}
static Value version(int,Args){Gil guard;return textValue(Py_GetVersion());}
PLUGIN("hajimu_python",API("呼出","call",call,3),API("名前付き呼出","call_kw",call,4),
       API("版","version",version,0))
