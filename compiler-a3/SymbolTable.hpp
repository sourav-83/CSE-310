#pragma once
#include <iostream>
#include <string>
#include <utility>
#include "ScopeTable.hpp"

class SymbolInfo;

using namespace std;

class SymbolTable{
    private:
    int numBuckets;
    int scopeCounter;
    ScopeTable* current;

public:
    SymbolTable(int n)
    {
        numBuckets = n;
        scopeCounter = 0;
        current = nullptr;
        enterScope();

    }
    //SymbolTable(const SymbolTable&) = delete;
    //SymbolTable& operator=(const SymbolTable&) = delete;

    ~SymbolTable()
    {
        while(current)
        {
            ScopeTable* parent = current->getParent();
            delete current;
            current = parent;
        }
    }

    void enterScope(ostream& out)
    {
        scopeCounter++;
        current = new ScopeTable(numBuckets, scopeCounter, current);
        out << "\tScopeTable# " << scopeCounter << " created\n";



    }

    void enterScope(){
        
        scopeCounter++;
        current = new ScopeTable(numBuckets, scopeCounter, current);

    }
    bool canExitScope()
    {
        return current && current->getParent() != nullptr;

    }
    bool exitScope(ostream& out)
    {
        if (!current || !current->getParent()) return false;
        string id = current->getId();
        ScopeTable*parent = current->getParent();
        delete current;
        current = parent;
        // out << "\tScopeTable# "<<id<<" removed\n";
        return true;

    }
    // bool insert(SymbolInfo* sym, ostream& out)
    // {
    //     pair<int,int> p = current->insert(sym);
    //     int bucket = p.first;
    //     int pos = p.second;
    //     if (bucket == -1)
    //     {
    //         out<< "\t'" << sym->getName() << "' " << "already exists in the current ScopeTable\n";
    //         delete sym;
    //         return false;
    //     }
    //     out << "\tInserted in ScopeTable# "<<current->getId() << " at position " << bucket+1 <<", " <<pos <<"\n";
    //     return true;
    // }
    bool remove(string& name, ostream& out)
    {
        pair<int,int> p = current->deleteSymbol(name);
        int bucket = p.first;
        int pos = p.second;
        if (bucket == -1)
        {
            out<< "\tNot found in the current ScopeTable\n";
            return false;
        }
        out << "\tDeleted '"<<name << "' from ScopeTable# " << current->getId() << " at position " << bucket+1<<", "<<pos<<"\n";
        return true;
    }
    SymbolInfo* lookUp(string& name, ostream& out)
    {
        ScopeTable* scope = current;
        while (scope) {
            int bucket = 0, pos = 0;
            SymbolInfo* sym = scope->lookUp(name, &bucket, &pos);
            if (sym) {
                out << "\t'" <<name<<"' found in ScopeTable# "<< scope->getId() << " at position "<<bucket+1<<", "<<pos<<"\n";
                return sym;
            }
            scope = scope->getParent();
        }
        out<< "\t'"<<name<<"' not found in any of the ScopeTables\n";
        return nullptr;
    }
    void printCurrent(ostream& out)
    {
        current->print(out);
    }

    // ---- added for Assignment 3 ----
    // Check/lookup ONLY in the current (innermost) scope -- used to detect
    // "multiple declaration" without walking up to parent scopes.
    bool existsInCurrentScope(string& name)
    {
        return current->lookUp(name) != nullptr;
    }
    SymbolInfo* getFromCurrentScope(string& name)
    {
        return current->lookUp(name);
    }
    string getCurrentScopeId()
    {
        return current->getId();
    }

    // Silent cascading lookup (searches current scope, then parents, up to global)
    // with no diagnostic output -- used when resolving a variable/function at a
    // USE site (as opposed to existsInCurrentScope, which is for declaration checks).
    SymbolInfo* lookUpSilent(string& name)
    {
        ScopeTable* scope = current;
        while (scope)
        {
            SymbolInfo* sym = scope->lookUp(name);
            if (sym) return sym;
            scope = scope->getParent();
        }
        return nullptr;
    }

    // Exit the current scope, printing it to `out` first (the original
    // exitScope() above has this line commented out). This is what the
    // Visitor should call whenever a scope needs to be shown in log.txt
    // right before it disappears.
    bool exitScopeWithPrint(ostream& out)
    {
        if (!current || !current->getParent()) return false;
        current->print(out);
        ScopeTable* parent = current->getParent();
        delete current;
        current = parent;
        return true;
    }
    // void printAll(ostream& out)
    // {
    //     ScopeTable* scope = current;
    //     string indent = "\t";
    //     while (scope)
    //     {
    //         scope->print(out, indent);
    //         scope = scope->getParent();
    //         indent += "\t";
    //     }
    // }
   bool insert(SymbolInfo* sym, ostream& logFile) {
    int bucket = -1, pos = -1;
    // Check current scope table only
    SymbolInfo* existing = current->lookUp(sym->getName(), &bucket, &pos);
    
    if (existing != nullptr) {
        logFile << "< " << sym->getName() << " : " << sym->getType() 
                << " > already exists in ScopeTable# " << current->getId() 
                << " at position " << bucket << ", " << pos << "\n";
        delete sym;
        return false;
    }
    
    current->insert(sym);
    return true;
}


    void printAll(ostream& out)
    {
        ScopeTable* scope = current;
        bool first = true;
        while (scope)
        {
            if (!first) out << "\n\n\n";
            scope->print(out);
            scope = scope->getParent();
            first = false;
        }
    }
    void merge(ostream& out)
    {   
        ScopeTable* parent = current->getParent();
        string childId = current->getId();
        if (parent == nullptr)
        {
            out<<"Merge failed: no parent scope\n";
            return;
        }
        string parentId = current->getParent()->getId();

        bool success = current->merge(out);
        if (success) {
            
            out << "ScopeTable# " << childId << " merged with ScopeTable# " << parentId << "\n";
            exitScope(out);
        }

    }


    void quit(ostream& out)
    {
        while(current)
        {
            string id = current->getId();
            ScopeTable* parent = current->getParent();
            delete current;
            current = parent;
            // out<<"\tScopeTable# "<<id<<" removed\n";
        }
    }


};
