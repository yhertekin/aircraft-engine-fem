#ifndef NODE_H
#define NODE_H

#include <iostream>

class Node {
   public:
    double position;
    double temperature;

    Node(double pos, double temp) {
        position = pos;
        temperature = temp;
    }

    void printInfo() const {
        std::cout << "Node at position " << position << " m has temperature "
                  << temperature << " C" << std::endl;
    }
};

#endif