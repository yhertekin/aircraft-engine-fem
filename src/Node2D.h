#ifndef NODE2D_H
#define NODE2D_H

#include <iostream>

class Node2D {
   public:
    double x;
    double y;
    double temperature;

    Node2D(double xPos, double yPos, double temp) {
        x = xPos;
        y = yPos;
        temperature = temp;
    }

    void printInfo() const {
        std::cout << "Node at (" << x << ", " << y << ") m has temperature "
                  << temperature << " C" << std::endl;
    }
};

#endif
