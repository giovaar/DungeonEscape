#include "GameMap.h"
#include <iostream>
#include <fstream>

using namespace std;

GameMap::GameMap()
{
    PlayerCell = NULL;
    LoadMapFromFile();
    IsGameOver = false;
}

void GameMap::Draw()
{
    for(int i = 0; i < 15; i++)
    {
        for(int p = 0; p < 10; p++)
        {
            cout << cells[i][p].id;
        }

        cout << endl;
    }
}

bool GameMap::setPlayerCell(int PlayerX, int PlayerY)
{
    if(PlayerX < 0 || PlayerX >= 10 || PlayerY < 0 || PlayerY >= 15)
    {
        return false;
    }

    if(cells[PlayerY][PlayerX].IsBlocked() == false)
    {
        if(cells[PlayerY][PlayerX].id == '$')
        {
            DrawVictory();
            IsGameOver = true;
            return true;
        }
        else
        {
            if(PlayerCell != NULL)
            {
                PlayerCell->id = ' ';
            }

            PlayerCell = &cells[PlayerY][PlayerX];
            PlayerCell->id = 'H';
        }

        return true;
    }
    else
    {
        return false;
    }
}

void GameMap::DrawIntro()
{
    string line;
    ifstream MyFile("Intro.txt");

    if(MyFile.is_open())
    {
        while(getline(MyFile, line))
        {
            cout << line << endl;
        }

        cout << endl;
        cout << "Presiona ENTER para continuar..." << endl;
        cin.get();
    }
    else
    {
        cout << "ERROR : INTRO COULD NOT BE LOADED" << endl;
    }
}

void GameMap::DrawVictory()
{
    string line;
    ifstream MyFile("Victory.txt");

    if(MyFile.is_open())
    {
        while(getline(MyFile, line))
        {
            cout << line << endl;
        }

        cin.get();
    }
    else
    {
        cout << "ERROR : VICTORY COULD NOT BE LOADED :( " << endl;
    }
}

void GameMap::LoadMapFromFile()
{
    string line;
    int row = 0;

    ifstream MyFile("Map.txt");

    if(MyFile.is_open())
    {
        while(getline(MyFile, line) && row < 15)
        {
            for(int p = 0; p < line.length() && p < 10; p++)
            {
                if(line[p] == '0')
                {
                    cells[row][p].id = ' ';
                }
                else
                {
                    cells[row][p].id = line[p];
                }
            }

            row++;
        }
    }
    else
    {
        cout << "ERROR : MAP FILE COULD NOT BE LOADED" << endl;
    }
}
