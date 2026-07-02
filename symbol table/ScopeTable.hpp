#include "SymbolInfo.hpp"
#include <iostream>
#include <string>

using namespace std;

class ScopeTable {
    private:
    int id;
    int numBuckets;
    SymbolInfo** buckets;
    ScopeTable* parentScope;

    unsigned int SDBMHash(string str) {
        unsigned int hash = 0;
        unsigned int len = str.length();
        for (unsigned int i = 0; i < len; i++)
        {
            hash = ((str[i]) + (hash << 6) + (hash << 16)- hash) % (unsigned int) numBuckets;
        }
        return hash;
    }

    public:
    ScopeTable(int n, int ScopeId, ScopeTable* parent = nullptr)
    {
        id = ScopeId;
        numBuckets = n;
        parentScope = parent;
        buckets = new SymbolInfo*[numBuckets];
        for (int i=0; i<numBuckets; i++) buckets[i] = nullptr;

    }
    ~ScopeTable()
    {
        for (int i=0; i<numBuckets; i++)
        {
            SymbolInfo* current = buckets[i];
            while (current)
            {
                SymbolInfo* temp = current->next;
                delete current;
                current = temp;
            }
        }
        delete[] buckets;
    }
    int getId()
    {
        return id;
    }
    ScopeTable* getParent()
    {
        return parentScope;
    }

    pair<int,int> insert(SymbolInfo* sym)
    {
        int bucket = (int) SDBMHash(sym->getName());
        SymbolInfo* current = buckets[bucket];
        while(current)
        {
            if (current->getName() == sym->getName()) return {-1, -1};
            current = current->next;
        }
        int pos = 1;
        current = buckets[bucket];
        while(current)
        {
            pos++;
            current = current->next;
        }
        sym->next = nullptr;
        if (!buckets[bucket])
        {
            buckets[bucket] = sym;
        }
        else
        {
            current = buckets[bucket];
            while(current->next)
            {
                current = current->next;
            }
            current->next = sym;

        }

        return {bucket, pos};

    }

    SymbolInfo* lookUp(string& name, int* outBucket = nullptr, int* outPos = nullptr)
    {
        int bucket = (int) SDBMHash(name);
        SymbolInfo* current = buckets[bucket];
        int pos = 1;
        while(current)
        {
            if (current->getName() == name)
            {
                if (outBucket) *outBucket = bucket;
                if (outPos) *outPos = pos;
                return current;
            }
            pos++;
            current = current->next;
        }

        return nullptr;
    }

    pair<int,int> deleteSymbol(string& name)
    {
        int bucket = (int) SDBMHash(name);
        SymbolInfo* current = buckets[bucket];
        SymbolInfo* prev = nullptr;
        int pos = 1;
        while(current)
        {
            if (current->getName() == name)
            {
                if (prev) prev->next = current->next;
                else buckets[bucket] = current->next;
                current->next = nullptr;
                delete current;
                return {bucket, pos};
            }

            prev = current;
            current = current->next;
            pos++;
        }
        return {-1,-1};
    }

    void print(ostream& out, const string& indent = "")
    {
        out << indent << "ScopeTable# " << id << "\n";
        for (int i=0; i<numBuckets; i++)
        {
            out<< indent << i+1 << "--> ";
            SymbolInfo* current = buckets[i];
            while (current)
            {
                out<<current->toString()<<" ";
                current = current->next;

            }
            out << "\n";
        }


    }


};
