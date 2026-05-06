#include "Player.h"
#include <iostream>

using namespace std;

Player::Player()
{
    x = 1;
    y = 1;

    lastX = x;
    lastY = y;
}

void Player::CallInput()
{
    char UserInput = ' ';

    cin >> UserInput;

    lastX = x;
    lastY = y;

    switch(UserInput)
    {
        case 'w':
            y -= 1;
            break;

        case 's':
            y += 1;
            break;

        case 'a':
            x -= 1;
            break;

        case 'd':
            x += 1;
            break;

        default:
            cout << "Comando no valido." << endl;
            break;
    }

    cout << "Mi jugador esta en la coordenadas: " << x << "," << y << endl;
}

void Player::ResetToSafePosition()
{
    x = lastX;
    y = lastY;
}
