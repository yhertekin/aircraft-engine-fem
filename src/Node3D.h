#ifndef NODE3D_H
#define NODE3D_H

#include <iostream>

class Node3D {
   public:
    double x;
    double y;
    double z;
    double temperature;

    Node3D(double xPos, double yPos, double zPos, double temp) {
        x = xPos;
        y = yPos;
        z = zPos;
        temperature = temp;
    }

    void printInfo() const {
        std::cout << "Node at (" << x << ", " << y << ", " << z
                  << ") m has temperature " << temperature << " C"
                  << std::endl;
    }
};

#endif
