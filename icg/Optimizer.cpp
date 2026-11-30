#include "Optimizer.hpp"
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cctype>
#include <unordered_map>

using namespace std;

string trim(string s)
{
    int start = 0;
    int end = s.length() - 1;

    while (start <= end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
    {
        start++;
    }
    while (end >= start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n'))
    {
        end--;
    }
    if (start > end) return "";

    return s.substr(start, end - start + 1);
}

string toUpper(string s)
{
    for (int i = 0; i < s.length(); i++)
    {
        s[i] = toupper(s[i]);
    }

    return s;
}

string removeComment(string s)
{
    int position = s.find(';');

    if (position != string::npos)
    {
        return s.substr(0, position);
    }

    return s;
}




vector<string> tokenize(string line)
{
    vector<string> tokens;

    line = removeComment(line);

    line = trim(line);

    if (line == "")
        return tokens;


    int spacePosition = line.find_first_of(" \t");

    string mnemonic;

    if (spacePosition == string::npos)
    {
        mnemonic = line;
    }
    else
    {
        mnemonic = line.substr(0, spacePosition);
    }

    mnemonic = toUpper(mnemonic);

    tokens.push_back(mnemonic);


    if (spacePosition != string::npos)
    {
        string operands = line.substr(spacePosition);

        operands = trim(operands);

        stringstream ss(operands);

        string operand;

        while (getline(ss, operand, ','))
        {
            operand = trim(operand);
            tokens.push_back(operand);
        }
    }

    return tokens;
}



vector<string> removeRedundantMov(vector<string> lines)
{
    vector<string> result;

    for (int i = 0; i < lines.size(); i++)
    {
        string currentLine = lines[i];

        vector<string> currentTokens = tokenize(currentLine);


        if (currentTokens.size() == 3 &&
            currentTokens[0] == "MOV" &&
            result.size() > 0)
        {
            string previousLine = result.back();

            vector<string> previousTokens = tokenize(previousLine);


            if (previousTokens.size() == 3 &&
                previousTokens[0] == "MOV")
            {
                
                if (currentTokens[1] == previousTokens[2] &&
                    currentTokens[2] == previousTokens[1])
                {
                    continue;
                }
            }
        }

        result.push_back(currentLine);
    }

    return result;
}



vector<string> removeRedundantPushPop(vector<string> lines)
{
    vector<string> result;

    for (int i = 0; i < lines.size(); i++)
    {
        string currentLine = lines[i];

        vector<string> currentTokens = tokenize(currentLine);


        if (currentTokens.size() == 2 &&
            currentTokens[0] == "POP" &&
            result.size() > 0)
        {
            string previousLine = result.back();

            vector<string> previousTokens = tokenize(previousLine);


            if (previousTokens.size() == 2 &&
                previousTokens[0] == "PUSH")
            {
                if (previousTokens[1] == currentTokens[1])
                {
                    result.pop_back();

                    continue;
                }
            }
        }

        result.push_back(currentLine);
    }

    return result;
}




vector<string> removeRedundantArith(vector<string> lines)
{
    vector<string> result;

    for (int i = 0; i < lines.size(); i++)
    {
        string currentLine = lines[i];

        vector<string> tokens = tokenize(currentLine);


        if (tokens.size() == 3)
        {
            string instruction = tokens[0];
            string operand2 = tokens[2];



            bool addOrSubZero = false;

            if ((instruction == "ADD" ||
                 instruction == "SUB") &&
                operand2 == "0")
            {
                addOrSubZero = true;
            }

            bool mulOne = false;

            if ((instruction == "MUL" ||
                 instruction == "IMUL") &&
                operand2 == "1")
            {
                mulOne = true;
            }


            if (addOrSubZero || mulOne)
            {
                continue;
            }
        }



        result.push_back(currentLine);
    }

    return result;
}





bool isLabelLine(const string& line, string& label)
{
    string t = trim(removeComment(line));

    if (t == "") return false;
    if (t.back() != ':') return false;

    
    if (t.find(' ') != string::npos || t.find('\t') != string::npos)
    {
        return false;
    }

    label = t;
    return true;
}


vector<string> removeRedundantLabels(vector<string> lines)
{
    vector<string> result;
    vector<int> keptOriginalIndex; 

    unordered_map<string, string> redirect;

    int n = lines.size();
    int i = 0;

    while (i < n)
    {
        string label;

        if (!isLabelLine(lines[i], label))
        {
            result.push_back(lines[i]);
            i++;
            continue;
        }

        vector<string> group;
        int j = i;

        while (j < n)
        {
            string label2;

            if (isLabelLine(lines[j], label2))
            {
                group.push_back(label2);
                j++;
            }
            else
            {
                break;
            }
        }

        if (group.size() > 1)
        {
            string survivor = group.back();

            for (int k = 0; k + 1 < (int)group.size(); k++)
            {
                redirect[group[k]] = survivor;
            }

            result.push_back(lines[j - 1]); 
        }
        else
        {
            result.push_back(lines[i]);
        }

        i = j;
    }

    if (!redirect.empty())
    {
        for (int k = 0; k < (int)result.size(); k++)
        {
            string& ln = result[k];

            for (auto& kv : redirect)
            {
                string oldTok = kv.first.substr(0, kv.first.length() - 1);  
                string newTok = kv.second.substr(0, kv.second.length() - 1);

                size_t pos = 0;

                while ((pos = ln.find(oldTok, pos)) != string::npos)
                {
                    size_t end = pos + oldTok.length();

                    bool leftOk = (pos == 0) ||
                        !(isalnum((unsigned char)ln[pos - 1]) || ln[pos - 1] == '_');
                    bool rightOk = (end >= ln.length()) ||
                        !(isalnum((unsigned char)ln[end]) || ln[end] == '_');

                    if (leftOk && rightOk)
                    {
                        ln.replace(pos, oldTok.length(), newTok);
                        pos += newTok.length();
                    }
                    else
                    {
                        pos = end;
                    }
                }
            }
        }
    }

    return result;
}




void runPeepholeOptimizer(const string& inputPath, const string& outputPath)
{

    ifstream inputFile(inputPath);

    vector<string> lines;

    string line;

    while (getline(inputFile, line))
    {
        lines.push_back(line);
    }

    inputFile.close();


  

    lines = removeRedundantMov(lines);


  

    lines = removeRedundantPushPop(lines);


  
    lines = removeRedundantArith(lines);



    lines = removeRedundantLabels(lines);



    ofstream outputFile(outputPath);

    for (int i = 0; i < lines.size(); i++)
    {
        outputFile << lines[i] << "\n";
    }

    outputFile.close();
}