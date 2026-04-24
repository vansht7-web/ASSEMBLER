/*
   Name: Vansh Toshniwal
   Roll No: 2401CS96
   I hereby declare that this work is my original work
*/
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <string>
#include <sstream>
#include <algorithm>
using namespace std;
vector<int> programmemory; //stores instructions loaded from object file
int mainmemory[1 << 24]; //simulates RAM
int A = 0; //accumulator
int B = 0; //second register

int PC = 0; //program counter
int SP = 0; //stack pointer
const int TRACE_LIMIT= 1e5; //instruction limit
int executedInstructions = 0; //no of instructions

pair<int,int> memAccess; //stores memory read/write instructions

string toHex(int value) //convert int to 8 digit hex string
{
    stringstream ss; //stringstream works like cout, but instead of printing to the terminal it stores the result inside a string.
    ss << setw(8) << setfill('0') << uppercase << hex << (unsigned int)value;
    return ss.str();
}
string getBaseName(const string &filename)
{
    size_t dot = filename.find_last_of('.');
    if(dot == string::npos)
        return filename;

    return filename.substr(0, dot);
}
void resetCPU()
{
    A = 0;
    B = 0;
    PC = 0;
    SP = 0;
    executedInstructions = 0;
}

void printISA()
{
    cout << "Opcode   Mnemonic   Operand\n";

    cout << "00       ldc        value\n";
    cout << "01       adc        value\n";
    cout << "02       ldl        offset\n";
    cout << "03       stl        offset\n";
    cout << "04       ldnl       offset\n";
    cout << "05       stnl       offset\n";

    cout << "06       add\n";
    cout << "07       sub\n";
    cout << "08       shl\n";
    cout << "09       shr\n";

    cout << "10       adj        value\n";
    cout << "11       a2sp\n";
    cout << "12       sp2a\n";

    cout << "13       call       offset\n";
    cout << "14       return\n";

    cout << "15       brz        offset\n";
    cout << "16       brlz       offset\n";
    cout << "17       br         offset\n";

    cout << "18       HALT\n";
}
string getMnemonic(int opcode)
{
    switch(opcode)
    {
        case 0: return "ldc";
        case 1: return "adc";
        case 2: return "ldl";
        case 3: return "stl";
        case 4: return "ldnl";
        case 5: return "stnl";
        case 6: return "add";
        case 7: return "sub";
        case 8: return "shl";
        case 9: return "shr";
        case 10: return "adj";
        case 11: return "a2sp";
        case 12: return "sp2a";
        case 13: return "call";
        case 14: return "return";
        case 15: return "brz";
        case 16: return "brlz";
        case 17: return "br";
        case 18: return "HALT";
        default: return "unknown";
    }
}
void loadProgram(const string &filename)
{
    ifstream file(filename, ios::binary);

    if(!file)
    {
        cout << "Error: Cannot open file\n";
        exit(0);
    }

    int word;

    while(file.read((char*)&word, sizeof(int))) //reads raw bites from the file
    {
        programmemory.push_back(word);
        mainmemory[programmemory.size() - 1] = word;
    }

    file.close();
}

void dumpMemory(const string &title, ostream &out)
{
    out << "Memory dump (" << title << ")\n";

    for(int i = 0; i < (1<<24); i += 4)
    {
        bool nonZero = false;

        // check if any value in this row is non-zero
        for(int j = 0; j < 4; j++)
        {
            if(mainmemory[i + j] != 0)
            {
                nonZero = true;
                break;
            }
        }

        // skip empty rows
        if(!nonZero)
            continue;

        out << toHex(i) << " : ";

        for(int j = 0; j < 4; j++)
        {
            out << toHex(mainmemory[i + j]) << " ";
        }

        out << endl;
    }
}

struct Instruction
{
    int opcode;
    int operand;
};

Instruction decode(int machineWord)
{
    Instruction inst;
    inst.opcode = machineWord & 0xFF;
    inst.operand = machineWord >> 8;

    return inst;
}

bool execute(const Instruction &inst, int mode)
{
    executedInstructions++;

    switch(inst.opcode)
    {
        case 0:
            B = A;
            A = inst.operand;
            break;

        case 1:
            A += inst.operand;
            break;

        case 2:
            B = A;
            A = mainmemory[SP + inst.operand];
            memAccess = {SP + inst.operand, A};
            break;

        case 3:
            memAccess = {SP + inst.operand, mainmemory[SP + inst.operand]};
            mainmemory[SP + inst.operand] = A;
            A = B;
            break;

        case 4:
            A = mainmemory[A + inst.operand];
            break;

        case 5:
            mainmemory[A + inst.operand] = B;
            break;

        case 6:
            A = A + B;
            break;

        case 7:
            A = B - A;
            break;

        case 8:
            A = B << A;
            break;

        case 9:
            A = B >> A;
            break;

        case 10:
            SP += inst.operand;
            break;

        case 11:
            SP = A;
            A = B;
            break;

        case 12:
            B = A;
            A = SP;
            break;

        case 13:
            B = A;
            A = PC;
            PC += inst.operand;
            break;

        case 14:
            PC = A;
            A = B;
            break;

        case 15:
            if(A == 0)
                PC += inst.operand;
            break;

        case 16:
            if(A < 0)
                PC += inst.operand;
            break;

        case 17:
            PC += inst.operand;
            break;

        case 18:
            return true;

        default:
            cout << "Invalid opcode\n";
            return true;
    }

    if(mode == 0)
    {
        string mnemonic = getMnemonic(inst.opcode);

        cout << "PC:" << toHex(PC)
             << " SP:" << toHex(SP)
             << " A:" << toHex(A)
             << " B:" << toHex(B)
             << " " << mnemonic;

        if(inst.opcode==0||inst.opcode==1||inst.opcode==2||
           inst.opcode==3||inst.opcode==4||inst.opcode==5||
           inst.opcode==10||inst.opcode==13||inst.opcode==15||
           inst.opcode==16||inst.opcode==17) //printing operand of those instructions which have operand
        {
            cout << " " << inst.operand;
        }

        cout << endl;
    }

    return false;
}

void runProgram(int mode)
{
    while(true)
    {
        if(PC >= (int)programmemory.size())
            break;

        if(mode == 0 && executedInstructions >= TRACE_LIMIT)
        {
            cout << "Trace limit reached (" << TRACE_LIMIT << " instructions). Possible infinite loop.\n";
            break;
        }

        int instructionWord = programmemory[PC];

        PC++;

        Instruction inst = decode(instructionWord);

        if(execute(inst, mode))
            break;
    }
}

void handleCommand(const string &cmd, const string &filename)
{
    string base = getBaseName(filename);

    if(cmd == "-trace")
    {
        runProgram(0);
        cout << executedInstructions << " instructions executed\n";
    }

    else if(cmd == "-before")
    {
        ofstream out(base + "_before.txt");
        dumpMemory("before execution", out);
        cout << "Memory dump written to " << base << "_before.txt\n";
        cout << executedInstructions << " instructions executed\n";
    }

    else if(cmd == "-after")
    {
        runProgram(0); // execute program first

        ofstream out(base + "_after.txt");
        dumpMemory("after execution", out);

        cout << "Memory dump written to " << base << "_after.txt\n";
        cout << executedInstructions << " instructions executed\n";
    }

    else if(cmd == "-isa")
    {
        printISA();
    }

    else
    {
        cout << "Invalid command\n";
    }

    // cout << executedInstructions << " instructions executed\n";
}

int main(int argc, char *argv[])
{
    if(argc != 3)
    {
        cout << "Usage: ./emu <command> <file.o>\n";
        return 0;
    }

    string command = argv[1];
    string filename = argv[2];

    loadProgram(filename);
    SP=0x1000;
    handleCommand(command, filename);

    return 0;
}