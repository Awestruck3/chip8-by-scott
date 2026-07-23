#include <cstdint>
#include <cstring>
#include <chrono>
#include <random> //Kinda silly that we're making a random number generation program using one


class Chip8{
    public:
        uint8_t registers[16]{}; //This represents the 16 8-bit registers you'd find on a Chip8 system
        uint8_t memory[4096]{}; //This represents the 4K RAM of a chip8
        uint16_t index{}; //Special register used to store memory addresses to be used by the registers. Basically, this moves data from the RAM to the CPU
        uint16_t pc{}; //Program counter: This register holds the address of the next instruction to execute. Due to instructions being 2bits in Chip8 this will always increment or decrement by 2
        uint16_t stack[16]{}; //The system stack. As PC are called they're added to the stack. As they return they're popped.
        uint8_t sp{}; //Stack pointer: acts as an index to keep track of what level in the stack you are. This only needs to be 8 bytes because the stack is only 16 layers deep
        uint8_t delayTimer{}; //Timer used for timing things. If it reaches 0 it will remain there, otherwise it will decrease from a provided value
        uint8_t soundTimer{}; //Same as above, but will emit sound when non-zero
        uint8_t inputKeys[16]{}; //Input keys for user input. There are only 16 keys in a chip 8 emulator
        uint32_t video[64 * 32]{}; //This represents the screen we will be drawing to
        uint16_t opcode; //This represents the instructions that will be sent from memory to registers

        std::default_random_engine randGen; //Requirement for rng. Engine which generates random bits which the distribution will use to create a random number
        std::uniform_int_distribution<uint8_t> randByte; //Requirement for rng. Class that returns a random number based on a defined range
        Chip8(); //constructor :D
        void loadRom(const char* filename);

        //!Below are the Chip8 instruction declarations. Look at: http://devernay.free.fr/hacks/chip8/C8TECH10.HTM

         
        /*
        *Note: Naming conventions    
        *nnn OR addr == lowest 12 bit value of instructions
        *n OR nibble == lowest 4 bit value of instructions
        *x == 4 bit value, lower 4 bits of the high byte of instruction (see byte layout below)
        *y == 4 bit value, higher 4 bits of the low byte of instruction (see byte layout below)
        *kk or nn == 8 bit constant value. Basically a number between 0 and 255
        *STARTING VALUES
        *0 - Machine and Screen Control
        *1 to 4 - Flow control (Jump, call, etc)
        *5 to 9 - Comparisons and math
        *A to E - Memory, Sprites, and Inputs
        *F - Timers, BCD, Memory IO
        *ADD = add 
        *SUB = subtract 
        *SHR = Logical shift to the right (same as bitwise >>)
        *SHL = Logical shift to the left (same as bitwise <<)
        *V = register
        *Vx refers to a 4 bit value(x) attached to a register (V) ergo Vx
        *VF exception: Special 16 bit register used in certain memory mapping occassions.


        *Byte layout:
        *In Chip8 bytes are laid out as follows:
        * High Low    High Low   (Bits)
        * 0101 1010 | 0001 1000
        *   High         Low     (Byte) 
        
        * REAL QUICK BITWISE OR TRUTH TABLE
        * 0 | 0 = 0
        * (0 | 1) | (1 | 0) | (1 | 1) = 1   
        * REAL QUICK BITWISE AND TRUTH TABLE
        * 1 | 1 = 1
        * (0 | 1) | (1 | 0) | (0 | 0) = 0     
        */

        void OP_00E0(); //Clear display
        void OP_00EE(); //Return from sub routine (return)
        void OP_1nnn(); //Jump to location nnn
        void OP_2nnn(); //Call subroutine at nnn
        void OP_3xkk(); //Skip next instruction if Vx == kk
        void OP_4xkk(); //Skip next instruction if Vx != kk
        void OP_5xy0(); //Skip next instruction if Vx = Vy
        void OP_6xkk(); //Set Vx = kk
        void OP_7xkk(); //Set Vx = Vx + kk
        void OP_8xy0(); //Set Vx = Vy
        void OP_8xy1(); //Set Vx = Vx OR Vy
        void OP_8xy2(); //Set Vx = Vx AND Vy
        void OP_8xy3(); //Set Vx = Vx XOR Vy
        void OP_8xy4(); //Set Vx = Vx + Vy, set VF = carry. If Vx + Vy > 255 VF = 1, else 0. This is to indicate carry over which is handled by VF
        void OP_8xy5(); //Set Vx = Vx - Vy, set VF = NOT borrow. If Vx > Vy VF = 1 (No borrow occurred), else VF = 0
        void OP_8xy6(); //Set Vx = Vx SHR 1. If the least significant bit of Vx is 1 then VF is set to 1, otherwise 0. Then Vx = Vx / 2. A right shift is performed (/2 division)and the least significant bit is saved in VF
        void OP_8xy7(); //Set Vx = Vy - Vx, set VF = NOT borrow. Same as OP_8xy5() but the Vy and Vx values are flipped
        void OP_8xyE(); //Set Vx = Vx SHL 1. If most significant bit of Vx = 1, set VF = 1, else 0. Vx is multiplied by 2
        void OP_9xy0(); //Skip next instruction if Vx != Vy
        void OP_Annn(); //Set index = nnn;
        void OP_Bnnn(); //Jump to location nnn + V0
        void OP_Cxkk(); //Vx = Random byte AND kk
        void OP_Dxyn(); //Display n-byte sprite starting at memory location of index at (Vx, Vy), set VF = collision. This is a collision checker
        void OP_Ex9E(); //Skip next instruction if the key with the value of Vx is pressed
        void OP_ExA1(); //Skip next instruction if the key with the value of Vx is NOT pressed
        void OP_Fx07(); //Set Vx = delay timer value
        void OP_Fx0A(); //Await keypress. Once keypress is made, store value in Vx
        void OP_Fx15(); //Set delay timer = Vx value
        void OP_Fx18(); //Set sound timer = Vx
        void OP_Fx1E(); //Set index = index + Vx
        void OP_Fx29(); //Set index = location of sprite for digit of Vx
        void OP_Fx33(); //Store BCD representation of Vx in index, index + 1, index + 2. This will take the hundreds digit and put it into index, the tens in index + 1, the ones in index + 2
        void OP_Fx55(); //Store V0 through Vx in memory starting at index
        void OP_Fx65(); //Read registers V0 through Vx from memory starting at index

        typedef void (Chip8::*Chip8Func)(); //Define a typedef to a void pointer called Chip8Func
        Chip8Func table[0xF + 1]; //Define the tables. It's worth noting that this is primarly an organizational thing
    	Chip8Func table0[0xE + 1];
    	Chip8Func table8[0xE + 1];
    	Chip8Func tableE[0xE + 1];
    	Chip8Func tableF[0x65 + 1];

        void Table0();
        void Table8();
        void TableE();
        void TableF();
        void OP_NULL();

        void cycle();
    };

