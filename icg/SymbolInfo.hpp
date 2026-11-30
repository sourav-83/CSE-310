#pragma once
#include <iostream>
#include <string>
#include <vector>

using namespace std;

struct FieldInfo {
    string type;
    string name;
    FieldInfo* next;
    FieldInfo(const string& t, const string& n)
    {
        type = t;
        name = n;
        next = nullptr;
    }
};

class SymbolInfo {
    private:
    string name;
    string type;
    string returnType;
    FieldInfo* paramHead;
    FieldInfo* fieldHead;


    string varType;
    bool arrayFlag = false;
    int arrSize = 0;
    bool isFunc = false;
    string funcReturnType;
    vector<string> paramTypeList;
    bool isDefined = false;

    bool globalflag = false;
    int stackOffset = 0;


    public:
    SymbolInfo* next;
    SymbolInfo(string& n, string& t)
    {
        name = n;
        type = t;
        returnType = "";
        paramHead = nullptr;
        fieldHead = nullptr;
        next = nullptr;
    }
    ~SymbolInfo()
    {
        FieldInfo* current = paramHead;
        while(current)
        {
            FieldInfo* next = current->next;
            delete current;
            current = next;
        }
        current = fieldHead;
        while(current)
        {
            FieldInfo* next = current->next;
            delete current;
            current = next;
        }
    }
    

    void setVarType(const std::string& type) {
        varType = type;
    }

    const string& getVarType() const {
        return varType;
    }

    void setIsArray(bool value) {
        arrayFlag = value;
    }

    bool isArray() const {
        return arrayFlag;
    }

    void setArray(int size) {
        arrSize = size;
    }

    int getArraySize() const {
        return arrSize;
    }

    void setIsFunc(bool value) {
        isFunc = value;
    }

    bool getIsFunc() const {
        return isFunc;
    }

    void setFuncReturnType(const std::string& type) {
        funcReturnType = type;
    }

    const string& getFuncReturnType() const {
        return funcReturnType;
    }

    void setParamTypeList(const std::vector<std::string>& params) {
        paramTypeList = params;
    }

    const vector<std::string>& getParamTypeList() const {
        return paramTypeList;
    }

    void setIsDefined(bool value) {
        isDefined = value;
    }

    bool getIsDefined() const {
        return isDefined;
    }


    void setGlobal(bool value)
    {
        globalflag = value;
    }
     
    bool isGlobal()
    {
        return globalflag;
    }
    
    void setStackOffset(int offset)
    {
        stackOffset = offset;
    }

    int getStackOffset()
    { 
        return stackOffset;
    }




    string& getName()
    {
        return name;
    }
    string getType()
    {
        return type;
    }
    void setReturnType(string& rt)
    {
        returnType = rt;
    }
    void addParam(string& paramType)
    {
        FieldInfo* node = new FieldInfo(paramType, "");
        if(paramHead == nullptr)
        {
            paramHead = node;
            return;
        }
        FieldInfo* current = paramHead;
        while (current->next)
        {
            current = current->next;
        }
        current->next = node;
    }
    void addField(string& fieldType, string& fieldName)
    {
        FieldInfo* node = new FieldInfo(fieldType, fieldName);
        if(fieldHead == nullptr)
        {
            fieldHead = node;
            return;
        }
        FieldInfo* current = fieldHead;
        while (current->next)
        {
            current = current->next;
        }
        current->next = node;
    }
    string toString()
    {
        string s = "<" + name + "," + type;
        
        if (type == "FUNCTION")
        {
            s += "," + returnType + "<==(";
            FieldInfo* current = paramHead;
            while(current)
            {
                s += current->type;
                if (current->next) s += ",";
                current = current->next;
            }
            s += ")";

        }
        else if (type == "STRUCT" || type == "UNION")
        {
            s += ",{";
            FieldInfo* current = fieldHead;
            while(current)
            {
                s += "(" + current->type + "," + current->name + ")";
                if (current->next) s += ",";
                current = current->next;
            }
            s += "}";
        }

        s += ">";
        return s;
    }
};