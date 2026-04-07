# Beat-em-Up
Scrolling beat'em up game in C (SDL2) with custom memory management - PG academic project.
# 👊 Beat'em Up Project - C++ & SDL2

![Gameplay Demo](https://github.com/user-attachments/assets/6fb5912a-0db1-4410-80c8-d04f213fd005")

## 📌 About The Project
This is a single-player scrolling beat'em up game developed as an academic project during my 1st semester of Data Engineering at Gdańsk University of Technology]. The goal of the game is to traverse stages and defeat enemies using various actions and combos. 

What makes this project technically challenging is that it was built with **strict constraints**: the code had to be written without the use of C++ standard library components like `std::vector`, `std::string`, or any STL containers. All memory management and dynamic arrays were implemented manually from scratch.

## 🚀 Key Features
* **Custom Physics & Collision:** Implemented accurate hitboxes for different attack types (light/heavy) and managed state-driven animations.
* **Dynamic Memory Allocation:** The program parses the level preamble, dynamically allocates exact memory needed for objects, and validates the data using standard C file handling (`fopen`, `fread`).
* **Enemy AI:** Enemies feature state machines for different behaviors, including tracking the player, maintaining distance, or charging.

## 🛠️ Tech Stack
* **Language:** C 
* **Graphics Library:** SDL2 (2.0.3)
* **Standard:** Standard C library for I/O operations 

## 💻 How to Run
The project includes compilation scripts for Linux environments
1. Clone the repository.
2.Ensure you have the `sdl` directory and required bitmaps (`cs8x8.bmp`) in the root folder
3. Compile
   g++ -O2 -I./SDL2-2.0.10/include -L. -o main main1.cpp -lm -lSDL2 -lpthread -ldl -lrt
4. Run
   ./main
