#include <iostream>
#include <string>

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