/*
   Name: Vansh Toshniwal
   Roll No: 2401CS96
   I hereby declare that this work is my original work
*/
#include <iostream>
#include <fstream> //for reading and writing files
#include <vector>
#include <string>
#include <sstream> //for breaking lines into tokens
#include <map>
#include <iomanip> //for formatting the output(the hex formattin used in listing file)

using namespace std;


struct parsed //structure of line of assembly after parsing
{
    int lineno;
    string label;
    string mnemonic;
    string operand;
};

struct opinfo //stores info about instruction
{
    int opcode;
    bool hasoperand;
    bool isoffset;
};

struct errorinfo
{
    int lineno;
    string message;
};


vector<string> inputlines; //raw assembly lines read from the file
vector<parsed> program; //structured instructions after parsing
map<string, int> symboltable; //store label address
map<string, opinfo> optable; //opcode detils of instruction names
vector<errorinfo> errors;
vector<unsigned int> machinecode;
vector<string> warnings;
bool hashalt=false;
string removecomment(const string &line)
{
    size_t pos=line.find(';');

    if (pos!=string::npos)
        return line.substr(0,pos);

    return line;
}
bool validlabel(const string &label){
    if(label.empty()) return false;
    if(!isalpha(label[0])) return false;
    for(char c: label)
    {
        if(!isalnum(c)) return false;
    }
    return true;
}
void readfile(const string &filename)
{
    ifstream file(filename); //ifstream- C++ class used to read data from files
    if (!file)
    {
        cout << "Error: Cannot open file.\n";
        return;
    }
    string line;
    while (getline(file, line)) //reading file line by line
    {
        inputlines.push_back(line);
    }
    file.close();
}

void initializeopcodes() //building the isa table
{
    optable["ldc"]={0,true,false};
    optable["adc"]={1,true,false};
    optable["ldl"]={2,true,false};
    optable["stl"]={3,true,false};
    optable["ldnl"]={4,true,false};
    optable["stnl"]={5,true,false};
    optable["add"]= {6, false, false};
    optable["sub"]= {7,false,false};
    optable["shl"] = {8,false,false};
    optable["shr"] = {9,false,false};
    optable["adj"]  = {10, true,  false};
    optable["a2sp"] = {11, false, false};
    optable["sp2a"] = {12, false, false};
    optable["call"] = {13, true,  true};
    optable["return"] = {14, false, false};
    optable["brz"]  = {15, true,  true};
    optable["brlz"] = {16, true,  true};
    optable["br"]   = {17, true,  true};
    optable["HALT"] = {18, false, false};
}
string trim(const string &s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");

    if (start == string::npos) return "";
    return s.substr(start, end - start + 1);
}
void parselines()
{
    for (size_t i=0; i<inputlines.size(); ++i)
    {
        string line=removecomment(inputlines[i]);

        if (line.empty())
            continue;

        parsed p;
        p.lineno =static_cast<int>(i) + 1;
        p.label ="";
        p.mnemonic= "";
        p.operand ="";

        size_t colonPos=line.find(':');

        if (colonPos!=string::npos)
        {
            p.label=trim(line.substr(0,colonPos)); //extracting label seperated by :
            line=line.substr(colonPos+1);
        }

        istringstream iss(line); //istringstream- treats string as an input stream, just like cin
        iss >> p.mnemonic >> p.operand; //create an input stream named iss using 'line', now you can extract words from the stream
        p.mnemonic=trim(p.mnemonic);
        p.operand=trim(p.operand);
        if (!p.label.empty() || !p.mnemonic.empty())
            program.push_back(p);
    }
}
bool isnumber(const string &s) //checks if the number is a valid numeric constant
{
    if (s.empty())
        return false;

    size_t start=0;

    if (s[0]=='+' || s[0]=='-')
        start=1;

    if (start>=s.size()) //checking if only + or - is there
        return false;

    if (s.substr(start,2)=="0x" || s.substr(start,2)== "0X") //for hex, checking if the first two char is 0x
    {
        for (size_t i =start+2; i<s.size(); ++i)
        {
            if (!isxdigit(s[i])) //checks if s[i] lies in 0-9 or a-e or A-E
                return false;
        }
        return true;
    }

    if (s[start]=='0' && s.size()>start+1) //for octal,octal starts with 0
    {
        for (size_t i=start+1; i<s.size(); ++i)
        {
            if (s[i]<'0' || s[i]>'7')
                return false;
        }
        return true;
    }

    for (size_t i=start; i<s.size(); ++i) //for decimal
    {
        if (!isdigit(s[i]))
            return false;
    }

    return true;
}
int parsenumber(const string &s) //converts text numbers into integers
{
    if(!isnumber(s)){
        return 0;
    }
    int sign=1;
    size_t start=0; //first index where actual number starts

    if (s[0]=='+')
        start=1;
    else if (s[0]=='-')
    {
        sign=-1;
        start=1;
    }

    if (s.substr(start,2)=="0x" || s.substr(start,2)=="0X") //detect hex
        return sign * stoi(s.substr(start + 2),nullptr,16);

    if (s[start]=='0' && s.size()>start + 1) //detect octal
        return sign * stoi(s.substr(start),nullptr,8);

    return sign * stoi(s.substr(start),nullptr,10); //decimal
}
void firstpass() //builds symbol table and assign addresses to labels
{
    int loccounter=0; //tracks instruction address

    for (size_t i=0; i<program.size(); ++i)
    {
        if (!program[i].label.empty())
        {
            if(!validlabel(program[i].label))
            {
                errors.push_back({program[i].lineno,"Invalid label name"});
                continue;
            }
            if (symboltable.count(program[i].label))
            {
                errors.push_back({program[i].lineno,"Duplicate label"});
            }
            else //handling the SET mnemonic
            {
                if (program[i].mnemonic=="SET")
                {
                    if (program[i].operand.empty())
                        errors.push_back({program[i].lineno,"Missing operand for SET"});
                    else if(!isnumber(program[i].operand))
                    {
                        errors.push_back({program[i].lineno,"SET requires numeric constant"});
                    }
                    else
                        symboltable[program[i].label] = parsenumber(program[i].operand); //store constant value in label
                }
                else
                {
                    symboltable[program[i].label] = loccounter; //otherwise label stores address
                }
            }
        }

        if(!program[i].mnemonic.empty()){
            if(program[i].mnemonic != "SET"){
                loccounter++; // we increase update counter but not in case of SET because it doesnt generate machine code
            }
        }
    }
}

// bool isnumber(const string &s) //checks if the number is a valid numeric constant
// {
//     if (s.empty())
//         return false;

//     size_t start=0;

//     if (s[0]=='+' || s[0]=='-')
//         start=1;

//     if (start>=s.size()) //checking if only + or - is there
//         return false;

//     if (s.substr(start,2)=="0x" || s.substr(start,2)== "0X") //for hex, checking if the first two char is 0x
//     {
//         for (size_t i =start+2; i<s.size(); ++i)
//         {
//             if (!isxdigit(s[i])) //checks if s[i] lies in 0-9 or a-e or A-E
//                 return false;
//         }
//         return true;
//     }

//     if (s[start]=='0' && s.size()>start+1) //for octal,octal starts with 0
//     {
//         for (size_t i=start+1; i<s.size(); ++i)
//         {
//             if (s[i]<'0' || s[i]>'7')
//                 return false;
//         }
//         return true;
//     }

//     for (size_t i=start; i<s.size(); ++i) //for decimal
//     {
//         if (!isdigit(s[i]))
//             return false;
//     }

//     return true;
// }

// int parsenumber(const string &s)
// {
//     int sign=1;
//     size_t start=0;

//     if (s[0]=='+')
//         start=1;
//     else if (s[0]=='-')
//     {
//         sign=-1;
//         start=1;
//     }

//     if (s.substr(start,2)=="0x" || s.substr(start,2)=="0X")
//         return sign * stoi(s.substr(start + 2),nullptr,16);

//     if (s[start]=='0' && s.size()>start + 1)
//         return sign * stoi(s.substr(start),nullptr,8);

//     return sign * stoi(s.substr(start),nullptr,10);
// }

bool inrange(int value) //checking if the number fits in 24bits
{
    return value>=-8388608 && value<=8388607;
}

unsigned int encode(int opcode,int operand) //machine code format operand(24bits)|opcode(8bits)
{
    return ((operand) << 8) | (opcode & 0xFF);
}

void secondpass() //generates machine code,,resolves lable references,,calc branch offset,,issues warnings
{
    int pc=0;
    for (size_t i=0; i<program.size(); ++i)
    {
        
        string mnemonic=program[i].mnemonic;
        if(mnemonic=="HALT"){ //use to issue the HALT warning
            hashalt=true;
        }
        if (mnemonic.empty()){ //some parsed lines may contain only labels
            continue;
        } 
        if (mnemonic=="SET") //set does not generate machine code
        {
            continue;
        }

        if (mnemonic=="data")
        {
            if (!isnumber(program[i].operand)) //validate the number
            {
                errors.push_back({program[i].lineno, "Invalid number in data"});
                continue;
            }

            int value = parsenumber(program[i].operand);

            if (!inrange(value))
            {
                errors.push_back({program[i].lineno, "Data value out of 24-bit range"});
                continue;
            }

            machinecode.push_back((value)); //the machine code is the value of constant istelf
            pc++;
            continue;
        }

        if (!optable.count(mnemonic)) //checking if the mnemonic is a valid inst or not
        {
            errors.push_back({program[i].lineno, "Unknown instruction"});
            continue;
        }

        opinfo info = optable[mnemonic]; //extract info of the instruction
        int operandValue = 0;

        if (info.hasoperand) 
        {
            if (program[i].operand.empty()) //if inst requires operand and operand is missing
            {
                errors.push_back({program[i].lineno, "Missing operand"});
                continue;
            }

            string operand = program[i].operand;
            if(!isnumber(operand) && !symboltable.count(operand))
            {
                if(!validlabel(operand))
                {
                    errors.push_back({program[i].lineno, "Invalid label"});
                    continue;
                }
            }

            if (symboltable.count(operand)) //if operand is label
            {
                operandValue = symboltable[operand];

                if (info.isoffset){
                    operandValue=operandValue-(pc+1); // we are subtracting pc+1 because pc already moves to the next inst during execution
                    if(operandValue==-1){
                        warnings.push_back(
                            "Line "+to_string(program[i].lineno)+": branch instruction will cause infinite loop"
                        );
                    }
                }
                    
            }
            else if (isnumber(operand))
            {
                operandValue = parsenumber(operand);
            }
            else
            {
                errors.push_back({program[i].lineno, "Undefined label"});
                continue;
            }

            if (!inrange(operandValue))
            {
                errors.push_back({program[i].lineno, "Operand out of 24-bit range"});
                continue;
            }
        }
        else
        {
            if (!program[i].operand.empty()) //if there is operand in an inst which does not require operand
            {
                errors.push_back({program[i].lineno, "Unexpected operand"});
                continue;
            }
        }

        machinecode.push_back(encode(info.opcode, operandValue));
        pc++;
    }
}

void createobjectfile(const string &filename)
{
    ofstream out(filename, ios::binary); //write data to the file

    for (size_t i=0; i<machinecode.size(); ++i) //write() expects a pointer to bytes thats why we cast to char*
        out.write((char*)&machinecode[i], sizeof(unsigned int)); //number of bytes=4,,write 4 bytes of this inst in the file

    out.close();
}

void createlistingfile(const string &filename)
{
    ofstream out(filename); 

    int pc = 0;
    int mcIndex = 0; //index of machine code vector

    for (size_t i = 0; i < program.size(); i++)
    {
        
        if (!program[i].label.empty())
        {
            out << hex << setw(8) << setfill('0') << pc  << "          " << program[i].label << ":" << endl; //setw: setswidth  setfill:set empty space to 0
        }
        if (program[i].mnemonic == "SET")
        {
            out << hex << setw(8) << setfill('0') << pc<< "          SET " << program[i].operand << endl;
            continue;
        }
        if (!program[i].mnemonic.empty())
        {
            out << hex << setw(8) << setfill('0') << pc << " ";
            out << hex << setw(8) << setfill('0') << machinecode[mcIndex];

            out << " " << program[i].mnemonic;

            if (!program[i].operand.empty())
                out << " " << program[i].operand;

            out << endl;
            pc++;
            mcIndex++;
        }
    }
    out.close();
}

string basename(const string &filename)
{
    size_t dotPos = filename.find_last_of('.'); //find_last_of searches last . from right to left
    if (dotPos == string::npos)
        return filename;
    return filename.substr(0, dotPos);
}

int main(int argc, char *argv[]) //argc-argument count,, argv=argument vector
{
    if (argc< 2)
    {
        cout << "Usage: ./asm <filename.asm>" << endl;
        return 0;
    }

    string inputFile = argv[1]; //extract filename from argument vector
    string baseName = basename(inputFile);

    initializeopcodes();
    readfile(inputFile);

    if (inputlines.empty())
    {
        cout << "Error: Cannot open file." << endl;
        return 0;
    }

    parselines();
    firstpass();
    secondpass();
    if(hashalt==false){
        warnings.push_back("Program has no HALT instruction (possible infinite execution)");
    }
    ofstream logFile(baseName + ".log");

    if (!errors.empty() || !warnings.empty())
    {
        for (size_t i = 0; i < errors.size(); ++i)
            logFile << "Line " << errors[i].lineno
                    << ": " << errors[i].message << endl;
        if(!warnings.empty()){
            for(size_t i=0; i<warnings.size(); i++){
                logFile << "Warning: " << warnings[i] << endl;
            }
        }
        logFile.close();
        if(errors.empty() && !warnings.empty()){
            cout << "Assembly succesful(no errors)" << endl;
            cout << "Warnings issued, see "<<baseName<<".log" << endl;
        }
        if(!errors.empty()){
            cout << "Errors found. See " << baseName << ".log" << endl;
        }
        if(!errors.empty()) return 0;
    }
    else
    {
        logFile << "Assembly successful. No errors." << endl;
        logFile.close();
    }

    createobjectfile(baseName + ".o");
    createlistingfile(baseName + ".lst");

    cout << "Assembly successful." << endl;

    return 0;
}