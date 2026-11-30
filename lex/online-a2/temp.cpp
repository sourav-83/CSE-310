#include <bits/stdc++.h>

using namespace std;

#define MAX_STACK 1000

char *Stack[MAX_STACK];
int top = -1;

void push(const char *tag) {
    if (top >= MAX_STACK - 1) {
        fprintf(stderr, "Stack overflow\n");
        exit(1);
    }
    Stack[++top] = strdup(tag);
}

char* pop() {
    if (top < 0) return NULL;
    return Stack[top--];
}

int main()
{
    
    //push("<book>");
    auto x = pop();
    if (x == NULL) {cout<<"null"; return 0;}
    if (strcmp("<book>", x) == 0) cout<<"yes";
    else cout << "no";

}