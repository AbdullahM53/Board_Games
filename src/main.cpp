#include "BoardGame_Framework.h"
// #include "SUS_Game.h"
#include "FourInARow_Game.h"
#include "XO5x5_Game.h"
#include "WordXO_Game.h"
#include "Individual/Misere/Misere_Game.h"
#include "Diamond_Game.h"
#include "XO4x4_Game.h"
#include "Pyramid_Game.h"
#include "Numerical_Game.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"
#include <iostream>
#include <limits>
#include <memory>

template <typename T, typename BoardType, typename UIType>
void launch_game()
{
    auto ui = std::make_shared<UIType>();
    auto board = std::make_shared<BoardType>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> game(board, players, ui);
    game.run();
}

void print_menu()
{
    std::cout << "\n========================================\n"
              << "        FCAI Board Games Menu\n"
              << "========================================\n"
              << "  1. Classic X-O (3x3)\n"
              << "  2. SUS Game\n"
              << "  3. Four in a Row\n"
              << "  4. 5x5 Tic-Tac-Toe\n"
              << "  5. Word Tic-Tac-Toe\n"
              << "  6. Misere Tic-Tac-Toe\n"
              << "  7. Diamond Tic-Tac-Toe\n"
              << "  8. 4x4 Moving Tic-Tac-Toe\n"
              << "  9. Pyramid Tic-Tac-Toe\n"
		      << " 10. Numerical Tic-Tac-Toe\n"
              << " 11. Infinity Tic-Tac-Toe\n"
              << "  0. Exit\n"
              << "========================================\n"
              << "Choose a game: ";
}

int main()
{
    while (true)
    {
        print_menu();

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0)
        {
            std::cout << "Good Bye :) ";
            break;
        }

        switch (choice)
        {
        /*
        case 1:
            launch_game<char, SUSBoard, SUSConsoleUI>();
            break;
        case 2:
            launch_game<char, SUSBoard, SUSConsoleUI>();
            break;
			*/
        case 3:
            launch_game<char, FourInARowBoard, FourInARowConsoleUI>();
            break;
        
        case 2:
            launch_game<char, FourInARowBoard, FourInARowConsoleUI>();
            break;
        
        case 4:
            launch_game<char, XO5x5Board, XO5x5ConsoleUI>();
            break;
        
        case 4:
            launch_game<char, WordXOBoard, WordXOConsoleUI>();
            break;
        
        case 5:
            launch_game<char, MisereBoard, MisereConsoleUI>();
            break;
        
        case 6:
            launch_game<char, DiamondBoard, DiamondConsoleUI>();
            break;

        
        case 7:
            launch_game<char, XO4x4Board, XO4x4ConsoleUI>();
            break;

        case 8:
            launch_game<char, PyramidBoard, PyramidConsoleUI>();
            break;

        case 9:
            launch_game<int, NumericalBoard, NumericalConsoleUI>();
            break;

        case 10: 
            launch_game<char, Infinity_Game, InfinityConsoleUI>(); 
            break;

        case 11: 
            launch_game<char, MemoryBoard, MemoryConsoleUI>(); 
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}