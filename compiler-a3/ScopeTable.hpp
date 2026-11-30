#include "SymbolInfo.hpp"
#include <iostream>
#include <string>

using namespace std;

class ScopeTable {

    private:
    string id;
    int numBuckets;
    SymbolInfo** buckets;
    ScopeTable* parentScope;

    
    // unsigned int SDBMHash(string str) {
    //     unsigned int hash = 0;
    //     auto *p = (unsigned char *) str.c_str(); 
    //     int c{};
    //     while ((c = *p++)) {
    //         hash = c + (hash << 6) + (hash << 16) - hash;
    //     }
    //     return hash % (unsigned int) numBuckets; 
    // }
    // unsigned int SDBMHash(string str) {
    //     unsigned int hash = 0;
    //     unsigned int len = str.length();
    //     for (unsigned int i = 0; i < len; i++)
    //     {
    //         hash = ((str[i]) + (hash << 6) + (hash << 16)- hash) % (unsigned int) numBuckets;
    //     }
    //     return hash;
    // }
    // NOTE: replaced with a plain ASCII-sum hash (mod numBuckets).
    // This is the hash that matches the bucket indices shown in the
    // sample log.txt files (verified against x->0, y->1, z->2, a->7,
    // main->1, func->8, foo->24, var->29, correct_foo->3, foo2->14, ...
    // all with numBuckets = 30).
    unsigned int SDBMHash(string p) {
        unsigned int sum = 0;
        for (unsigned char c: p)
        {
            sum += c;
        }
        return sum % numBuckets;
    }

    public:
    int children;
    
    ScopeTable(int n, int ScopeId, ScopeTable* parent = nullptr)
    {
        numBuckets = n;
        parentScope = parent;
        if (parent == nullptr)
        {
            id = "1";

        }
        else
        {   
            parent->children++;  
            id = parent->getId() + "." + to_string(parent->children);
           
        }

        buckets = new SymbolInfo*[numBuckets];
        for (int i=0; i<numBuckets; i++) buckets[i] = nullptr;
        children = 0;

    }

    //ScopeTable(const ScopeTable&) = delete;
    //ScopeTable& operator=(const ScopeTable&) = delete;

    ~ScopeTable()
    {   
        if(buckets) { 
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
    }
    string getId()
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
        int pos = 0;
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

    // void print(ostream& out, const string& indent = "")
    // {
    //     out << indent << "ScopeTable# " << id << "\n";
    //     for (int i=0; i<numBuckets; i++)
    //     {
    //         out<< indent << i+1 << "--> ";
    //         SymbolInfo* current = buckets[i];
    //         while (current)
    //         {
    //             out<<current->toString()<<" ";
    //             current = current->next;

    //         }
    //         out << "\n";
    //     }


    // }
    void print(ostream& out)
    {
        out << "ScopeTable # " << id << "\n";
        for (int i = 0; i < numBuckets; i++)
        {
            if (buckets[i] == nullptr) continue;

            out << " " << i << " --> ";
            SymbolInfo* current = buckets[i];
            while (current)
            {
                out << "< " << current->getName() << " , " << current->getType() << " >";
                if (!current->getIsFunc()) out << " "; // trailing space only for variables
                current = current->next;
            }
            out << "\n";
        }
    }

    bool merge(ostream& out)
    {
        if (parentScope == nullptr) return false;

        for (int i=0; i<numBuckets; i++)
        {
            
            SymbolInfo* current = buckets[i];
            while (current)
            {
                string name = current->getName();
                SymbolInfo* sym = parentScope->lookUp(name);
                if (sym != nullptr) 
                {
                    out<< "Merge failed: '" << name << "' already exists in parent ScopeTable\n";
                    return false;
                }
      
                current = current->next;
            
            
        }
    }

        for (int i=0; i<numBuckets; i++)
        {

            SymbolInfo* current = buckets[i];
            while (current)
            {
                SymbolInfo* next = current->next;
                current->next = nullptr;
                parentScope->insert(current);                
      
                current = next;
            }
            
        }

        delete[] buckets;

        buckets = nullptr;
        numBuckets = 0;
       

        return true;

        
    }



};