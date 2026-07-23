#include "chip8.h"
#include <iostream>
#include <fstream>
#include <filesystem>

const unsigned int START_ADDRESS = 0x200; //Instructions must start here as data before this is reserved for fonts
const unsigned int FONTSET_SIZE = 80; //We require 80 bytes to set our fonts
const unsigned int FONTSET_START_ADDRESS = 0x50; //Starting point of font memory
const int VIDEO_WIDTH = 64; //Had to get these off Google
const int VIDEO_HEIGHT = 32; //Had to get these off Google

uint8_t fontset[FONTSET_SIZE] =
{
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
	0x20, 0x60, 0x20, 0x20, 0x70, // 1
	0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
	0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
	0x90, 0x90, 0xF0, 0x10, 0x10, // 4
	0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
	0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
	0xF0, 0x10, 0x20, 0x40, 0x40, // 7
	0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
	0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
	0xF0, 0x90, 0xF0, 0x90, 0x90, // A
	0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
	0xF0, 0x80, 0x80, 0x80, 0xF0, // C
	0xE0, 0x90, 0x90, 0x90, 0xE0, // D
	0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
	0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};


void Chip8::loadRom(const char* filename){
    //Open the file as a stream of binary and file pointer to the end
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if(file.is_open()){
        //Get size of file and allocate a buffer to hold contents
        std::streampos size = file.tellg(); //a streampos is, obviously, stream position where tellg() is a function used to return the position of the stream
        char* buffer = new char[size]; //tellg() above will have returned a number value at the end of the file, indicating it's size.

        file.seekg(0, std::ios::beg); //Set pointer to start of the file
        file.read(buffer, size); //Read one byte at a time from the file to the buffer
        file.close();

        //Load ROM contents into chip8 memory:
        for(long i = 0; i < size; i++){
            memory[START_ADDRESS+i] = buffer[i];
        }

        delete[] buffer;
    }
    else{
        std::cerr << "File failed to load" << filename << "\n";
        std::perror("Reason: ");
        std::cerr << "CWD: " << std::filesystem::current_path() << "\n";
        std::exit(EXIT_FAILURE);
    }
}

Chip8::Chip8(): randGen(std::chrono::system_clock::now().time_since_epoch().count()){
    pc = START_ADDRESS; //Override default constructor to ensure the program counter starts AFTER the font addresses
    for(unsigned int i = 0; i < FONTSET_SIZE; i++){
        memory[FONTSET_START_ADDRESS + i] = fontset[i]; //Load fonts into memory
    }

    randByte = std::uniform_int_distribution<uint8_t>(0,255U); //Assign randByte to a random unsigned int between 0 and 255

    // Set up function pointer table
	table[0x0] = &Chip8::Table0;
	table[0x1] = &Chip8::OP_1nnn;
	table[0x2] = &Chip8::OP_2nnn;
	table[0x3] = &Chip8::OP_3xkk;
	table[0x4] = &Chip8::OP_4xkk;
	table[0x5] = &Chip8::OP_5xy0;
	table[0x6] = &Chip8::OP_6xkk;
	table[0x7] = &Chip8::OP_7xkk;
	table[0x8] = &Chip8::Table8;
	table[0x9] = &Chip8::OP_9xy0;
	table[0xA] = &Chip8::OP_Annn;
	table[0xB] = &Chip8::OP_Bnnn;
	table[0xC] = &Chip8::OP_Cxkk;
	table[0xD] = &Chip8::OP_Dxyn;
	table[0xE] = &Chip8::TableE;
	table[0xF] = &Chip8::TableF;
	for (size_t i = 0; i <= 0xE; i++)
	{
		table0[i] = &Chip8::OP_NULL;
		table8[i] = &Chip8::OP_NULL;
		tableE[i] = &Chip8::OP_NULL;
	}
	table0[0x0] = &Chip8::OP_00E0;
	table0[0xE] = &Chip8::OP_00EE;
	table8[0x0] = &Chip8::OP_8xy0;
	table8[0x1] = &Chip8::OP_8xy1;
	table8[0x2] = &Chip8::OP_8xy2;
	table8[0x3] = &Chip8::OP_8xy3;
	table8[0x4] = &Chip8::OP_8xy4;
	table8[0x5] = &Chip8::OP_8xy5;
	table8[0x6] = &Chip8::OP_8xy6;
	table8[0x7] = &Chip8::OP_8xy7;
	table8[0xE] = &Chip8::OP_8xyE;
	tableE[0x1] = &Chip8::OP_ExA1;
	tableE[0xE] = &Chip8::OP_Ex9E;
	for (size_t i = 0; i <= 0x65; i++)
	{
		tableF[i] = &Chip8::OP_NULL;
	}
	tableF[0x07] = &Chip8::OP_Fx07;
	tableF[0x0A] = &Chip8::OP_Fx0A;
	tableF[0x15] = &Chip8::OP_Fx15;
	tableF[0x18] = &Chip8::OP_Fx18;
	tableF[0x1E] = &Chip8::OP_Fx1E;
	tableF[0x29] = &Chip8::OP_Fx29;
	tableF[0x33] = &Chip8::OP_Fx33;
	tableF[0x55] = &Chip8::OP_Fx55;
	tableF[0x65] = &Chip8::OP_Fx65;
}


void Chip8::Table0(){
    ((*this).*(table0[opcode & 0x000Fu]))();
}

void Chip8::Table8(){
    ((*this).*(table8[opcode & 0x000Fu]))();
}

void Chip8::TableE(){
    ((*this).*(tableE[opcode & 0x000Fu]))();
}

void Chip8::TableF(){
    ((*this).*(tableF[opcode & 0x00FFu]))();
}

void Chip8::OP_NULL(){}

//!Below are the instructions that the CHIP8 emulator can do:
void Chip8::OP_00E0() {//Clear display
    std::memset(video, 0, sizeof(video)); //Set all data in video display to 0 (no data)
}

void Chip8::OP_00EE(){ //Return from subroutine
    --sp; //Reduce our stack pointer by 1
    pc = stack[sp]; //Set the program back to the current stack pointer value (pop)
}

void Chip8::OP_1nnn(){ //Jump to location nnn
    uint16_t address = opcode & 0x0FFFu; //The address we're jumping to is the current opcode isolated to the bottom 12 bits (& 0x0FFFu)

    pc = address; //Now we set the program counter to the address to begin reading instructions from that point onward
}

void Chip8::OP_2nnn(){ //Call subroutine at nnn
    uint16_t address = opcode & 0x0FFFu; //Copied from OP_1nnn
    
    stack[sp] = pc; //Because we will need to return here, we tell the stack to hold the program counter's value at teh current stack pointer index.
    //Or, in other words "Hold onto this until I return"
    ++sp; //We then increment the stack pointer so we can add another layer onto the stack without overwriting our old position
    pc = address; //Same as 1nnn, we begin reading instructions at the newly defined address
}

void Chip8::OP_3xkk(){ //Skip next instruction if Vx == kk where V(x) represents a register and kk represents a hexidecimal value
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //This takes the current opcode, isolates the third nibble, then shifts it to the right to get a value, then assigns that to the register
    uint8_t byte = opcode & 0x00FFu; //Same as above without shifting the values to make a human readable number. This is the kk value as above
    if(registers[Vx] == byte){ //We check if the value held in the register that matched the opcode matches the value of the byte.
        pc+=2; //If the register's value and the byte match, increase the program pointer by 2 (skipping the next instruction)
    }
    //Skipping like this is used basically as an "if" statement in the system, but more compact. You would check this condition and skip if needed.
}

void Chip8::OP_4xkk(){ //Skip next instruction if Vx != kk. As above
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;  //Same as  in 3xkk
    uint8_t byte = opcode & 0x00FFu; //Same as in 3xkk

    if(registers[Vx] != byte){
        pc+=2; //Same as above but for maligned values
    }
}

void Chip8::OP_5xy0(){ //Skip next instruction if Vx = Vy
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //Vx = low bit of high byte
	uint8_t Vy = (opcode & 0x00F0u) >> 4u; //Vy = high bit of low byte

    if(registers[Vx] == registers[Vy]){ //Check whether these values are the same
        pc+=2; //If Vx == Vy increment program counter
    }

}

void Chip8::OP_6xkk(){ //Set Vx = kk
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //Vx = low bit of high byte right shifted
    uint8_t byte = opcode & 0x00FFu; //byte = lower 8 bits of opcode (0-255)

    registers[Vx] = byte; //Sets the value of the register at Vx to the value of byte
}

void Chip8::OP_7xkk(){ //Set Vx = Vx + kk
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; 
    uint8_t byte = opcode & 0x00FFu; 
    //Above is the same as 6xkk
    registers[Vx] += byte; //INCREASE value of register at Vx by the value of kk (byte)
}

void Chip8::OP_8xy0(){ //Sets Vx = Vy
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //Get lower bits of higher byte
    uint8_t Vy = (opcode & 0x00F0u) >> 4u; //Get higher bits of lower byte
    registers[Vx] = registers[Vy]; //This overwrites the value of Vx with the value of Vy0
}

void Chip8::OP_8xy1(){//Sets Vx = Vx OR Vy
    //Similar to 8xy0
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; 
    uint8_t Vy = (opcode & 0x00F0u) >> 4u; 
    registers[Vx] |= registers[Vy]; //Fuck you
}

void Chip8::OP_8xy2(){
    //Similar to 8xy0
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; 
    uint8_t Vy = (opcode & 0x00F0u) >> 4u; 
    registers[Vx] &= registers[Vy];
}

void Chip8::OP_8xy3(){
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

	registers[Vx] ^= registers[Vy]; //Insanity

}

void Chip8::OP_8xy4(){ //Set Vx = Vx + Vy, set VF = carry
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //Typical for the 8 series operations
	uint8_t Vy = (opcode & 0x00F0u) >> 4u; //Typical for the 8 series operations

    uint16_t sum = registers[Vx] + registers[Vy];
    if(sum > 255U){
        registers[0xF] = 1; //If the sum is greater than unsigned 255 we have to set the VF register (registers[0xF]) to 1, indicating rollover
    }
    else{
        registers[0xF] = 0; //Otherwise we set that tag to 0
    }

    registers[Vx] = sum & 0xFFu; //Here we set the sum to a wrapped value of sum. Example: 270 (1 0000 1110) bitmask and of 255 (0 1111 1111) would come out to 0 0000 1110, or 14
    //ESSENTIALLY this is, in more traditional C, registers[Vx] = sum % 255
}

void Chip8::OP_8xy5(){ //Set Vx = Vx - Vy, set VF = NOT borrow. If Vx > Vy VF = 0 else VF = 1
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //Typical for the 8 series operations
	uint8_t Vy = (opcode & 0x00F0u) >> 4u; //Typical for the 8 series operations
    
    if(registers[Vx] > registers[Vy]){
        registers[0xF] = 1; //Here Vx was greater than Vy, meaning the subtraction could be done without needing to borrow (or, go into negatives)
    }
    else{
        registers[0xF] = 0; //Here Vx was less than Vy, therefore the subtraction would be negative, and therefore we had to borrow
    }

    registers[Vx] -= registers[Vy]; //I'm not so sure how using registers[0xF] helps here...
}

void Chip8::OP_8xy6(){ //Set Vx = Vx SHR 1 
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    registers[0xF] = (registers[Vx] & 0x1u); //Save the least significant bit into VF
    registers[Vx] >>= 1; //Shift all binary values in registers[Vx] 1 spot to the right. This is essentially an integer division by 2
}

void Chip8::OP_8xy7(){ //Set Vx = Vy, set VF to NOT borrow
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

    registers[Vy] > registers[Vx] ? registers[0xF] = 1 : registers[0xF] = 0; //No reason not to do terniary. This is the same as 8xy5 but Vy - Vx instead of Vx - Vy
        
    registers[Vx] = registers[Vy] - registers[Vx];
}

void Chip8::OP_8xyE(){ //Set Vx = Vx SHL 1
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    registers[0xF] = (registers[Vx] & 0x80u) >> 7u; //Save the most significant bit into VF

    registers[Vx] <<= 1; //Save a bitshifted left by 1 value into register Vx effectively doubling value of Vx
}

void Chip8::OP_9xy0(){ //Skip next instruction if Vx != Vy
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t Vy = (opcode & 0x00F0u) >> 4u;

    if(registers[Vx] != registers[Vy]){
        pc += 2;
    }
}

void Chip8::OP_Annn(){ //Set index = nnn
    uint16_t address = opcode & 0x0FFFu; //Retrieve the address of the data which will be moved from RAM to CPU
    index = address; //Assign that address to the index to be used
}

void Chip8::OP_Bnnn(){ //Jump to location nnn + V0 
    uint16_t address = opcode & 0x0FFFu; //Once again, retrieving the address of the data we want to access
    pc = registers[0] + address; //Assigning the program counter to the location of the address, thereby jumping the CPU to that point
}

void Chip8::OP_Cxkk(){ //Set Vx to a random byte AND kk
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
    uint8_t byte = opcode & 0x00FFu; //We've seen these before. Extracting opcodes and finagling them as needed

    registers[Vx] = randByte(randGen) & byte; //Bitmasking to ensure range of number is 0-255
}

void Chip8::OP_Dxyn(){ //Display n-byte starting at memory location index at (Vx, Vy), set VF = collision
    uint8_t Vx = (opcode & 0x0F00u) >> 8u; //Retrieving relevent bits from opcode
    uint8_t Vy = (opcode & 0x00F0u) >> 4u; //Retrieving relevent bits from opcode
    uint8_t height = opcode & 0x000Fu; //Retrieve the height of the screen, stored in the first bit

    uint8_t xPos = registers[Vx] % VIDEO_WIDTH; //Found by taking the literal value and modulo by respective dimension
    uint8_t yPos = registers[Vy] % VIDEO_HEIGHT; //Found by taking the literal value and modulo by respective dimension

    registers[0xF] = 0; //Reset VF to 0
    for(unsigned int row = 0; row < height; ++row){
        uint8_t spriteByte = memory[index + row]; //Find the current byte using the memory address at the index at the row we're currently inspecting

        for(unsigned int col = 0; col < 8; ++col){ //Due to sprites being 8 pixels wide, and the width is 64 pixels, there will be 8 columns
            uint8_t spritePixel = spriteByte & (0x80u >> col); //Extract which pixel is in the current column, basically
            uint32_t* screenPixel = &video[(yPos + row) * VIDEO_WIDTH + (xPos + col)]; //Map the exact screen pixel to be updated
            
            if(spritePixel){ //Check that the current spritePixel is even in use
                if(*screenPixel == 0xFFFFFFFF){ //Check if the screenPixel matches a value in use
                    registers[0xF] = 1; //Indicate collision
                }

                *screenPixel ^= 0xFFFFFFFF; //XOR with the sprite pixel
            }
        }
    }
}

void Chip8::OP_Ex9E(){ //Skip the next instruction if the key with value Vx is pressed
    uint8_t Vx = (opcode & 0x0F00) >> 8u;

    uint8_t key = registers[Vx]; //Find which key has been pressed in the current register

    if(inputKeys[key]){ //If inputKeys[key] is on (matches)
        pc += 2; //Skip commandm incrementing pc by 2
    }
}

void Chip8::OP_ExA1(){ //Skip the next instruction if the key with value Vx is not pressed
    uint8_t Vx = (opcode & 0x0F00) >> 8u;

    uint8_t key = registers[Vx]; //Find which key has been pressed in the current register

    if(!inputKeys[key]){ //If inputKeys[key] is on (matches)
        pc += 2; //Skip commandm incrementing pc by 2
    }
}

void Chip8::OP_Fx07(){ //Set Vx = delay timer value
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    registers[Vx] = delayTimer;
}

void Chip8::OP_Fx0A(){ //Await keypress, then store that in Vx
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    if (inputKeys[0]) //Store keypress value into registers[Vx]
	{
		registers[Vx] = 0; //A better programmer than I would make this look nice
	}
	else if (inputKeys[1])
	{
		registers[Vx] = 1;
	}
	else if (inputKeys[2])
	{
		registers[Vx] = 2;
	}
	else if (inputKeys[3])
	{
		registers[Vx] = 3;
	}
	else if (inputKeys[4])
	{
		registers[Vx] = 4;
	}
	else if (inputKeys[5])
	{
		registers[Vx] = 5;
	}
	else if (inputKeys[6])
	{
		registers[Vx] = 6;
	}
	else if (inputKeys[7])
	{
		registers[Vx] = 7;
	}
	else if (inputKeys[8])
	{
		registers[Vx] = 8;
	}
	else if (inputKeys[9])
	{
		registers[Vx] = 9;
	}
	else if (inputKeys[10])
	{
		registers[Vx] = 10;
	}
	else if (inputKeys[11])
	{
		registers[Vx] = 11;
	}
	else if (inputKeys[12])
	{
		registers[Vx] = 12;
	}
	else if (inputKeys[13])
	{
		registers[Vx] = 13;
	}
	else if (inputKeys[14])
	{
		registers[Vx] = 14;
	}
	else if (inputKeys[15])
	{
		registers[Vx] = 15;
	}
	else //If no key press, decrement pc
	{
		pc -= 2;
	}
}

void Chip8::OP_Fx15(){ //Set delay timer = Vx
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	delayTimer = registers[Vx];
}

void Chip8::OP_Fx18(){ //Set sound timer = Vx
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

	soundTimer = registers[Vx];
}

void Chip8::OP_Fx1E(){ //Set index = index + Vx
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    index += registers[Vx];
}

void Chip8::OP_Fx29(){ //Set index = location of sprite for digit Vx
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t digit = registers[Vx];

    index = FONTSET_START_ADDRESS + (5 * digit); //Each font character is 5 bytes each, so we know the offset is by 5. Then we know the digit is based on Vx's value, we can extract from here easily
}

void Chip8::OP_Fx33(){ //Store bit code digit representation of Vx in memory at index, index + 1, index + 2
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;
	uint8_t value = registers[Vx]; //Value, in this scenario is a three digit value (0s in place of any digit by default)

    memory[index + 2] = value % 10; //This extracts the value in the ones column
    value /= 10; //Remove the ones value from the equation entirely

    memory[index + 1] = value % 10; //Extracts the tens from the value
    value /= 10;

    memory[index] = value % 10; //This nabs the hundreds place
}

void Chip8::OP_Fx55(){ //Store registers V0 through Vx in memory starting at index
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    for(uint8_t i = 0; i <= Vx; i++){ //Start to loop through registers beginning at V0 and going to, including, Vx
        memory[index + i] = registers[i]; //Assign the memory at the index, offset by i, the value of the register
    }
}

void Chip8::OP_Fx65(){ //Read from registers V0 through Vx from memory starting at index
    uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    for(uint8_t i = 0; i <= Vx; i++){
        registers[i] = memory[index + i]; //Same as before but opposite
    }
}

void Chip8::cycle(){ //This is where we implement fetch, decode, execute
    opcode = (memory[pc] << 8u) | memory[pc + 1]; //Fetch the opcode from memory
    pc+=2; //We have to increment the program counter before continuing onward.

    ((*this).*(table[(opcode & 0xF000u) >> 12u]))(); //Decode and execute the opcode

    //Decrement the delay timer if set
    if(delayTimer > 0){
        delayTimer--;
    }

    //Decrement sound timer if set
    if(soundTimer > 0){
        soundTimer--;
    }
}