//
//  main.cpp
//  combined-patterns-6 / apply the null object pattern
//

#include <iostream>
#include <vector>

class Canvas;
class ReplayCanvas;

class CanvasMemento {
    friend class Canvas;
    friend class ReplayCanvas;
    std::vector<std::string> shapes;
public:
    CanvasMemento(const std::vector<std::string>& shapes) : shapes(shapes) {};
};

class CanvasIterator {
public:
    virtual ~CanvasIterator() {};
    virtual const CanvasMemento& next() = 0;
    virtual bool isFinished() = 0;
};

class ForwardsIterator : public CanvasIterator {
    std::size_t currentPosition;
    std::vector<CanvasMemento>& history;
public:
    ForwardsIterator(std::vector<CanvasMemento>& history) : currentPosition(0), history(history) {};
    const CanvasMemento& next() override {
        const auto& current = history.at(currentPosition);
        currentPosition += 1;
        return current;
    }
    bool isFinished() override {
        return currentPosition >= history.size();
    }
};

class History {
public:
    virtual ~History() = default;
    virtual void addState(const CanvasMemento& newState) = 0;
    virtual CanvasMemento undo() = 0;
};

class CanvasHistory : public History {
    std::vector<CanvasMemento> oldStates;
public:
    void addState(const CanvasMemento& newState) override {
        oldStates.push_back(newState);
    }
    CanvasMemento undo() override {
        if (!oldStates.empty()) oldStates.pop_back();
        return oldStates.empty() ? CanvasMemento({}) : oldStates.back();
    }
    ForwardsIterator getForwardsIterator() {
        return ForwardsIterator(oldStates);
    }
};

class NullHistory : public History {
    CanvasMemento state{{}};
public:
    void addState(const CanvasMemento& newState) override {
        state = newState;
    }
    CanvasMemento undo() override {
        return state;
    }
};

class Canvas {
    std::vector<std::string> shapes;
    History* history;
public:
    Canvas(History* history) : history(history) {};
    void addShape(const std::string& newShape) {
        shapes.push_back(newShape);
        history->addState(CanvasMemento(shapes));
    };
    void undo() {
        shapes = history->undo().shapes;
    }
    void clearAll() {
        shapes.clear();
        history->addState(CanvasMemento(shapes));
    };
    std::vector<std::string> getShapes() { return shapes; };
};

class ReplayCanvas {
    std::vector<std::string> shapes;
    ForwardsIterator historyIterator;
public:
    explicit ReplayCanvas(CanvasHistory& history) : historyIterator(history.getForwardsIterator()) {}
    void replay() {
        while (!historyIterator.isFinished()) {
            shapes = historyIterator.next().shapes;
            std::cout << "The shapes are now: ";
            for (auto shape : shapes) {
                std::cout << shape << ", ";
            }
            std::cout << "\n";
        }
    }
};

int main() {
    NullHistory history;
    Canvas canvas(&history);

    canvas.addShape("rhombus");
    canvas.addShape("triangle");
    canvas.addShape("square");
    canvas.addShape("circle");

    std::cout << "Null canvas current shapes:\n";

    for (auto shape : canvas.getShapes()) {
        std::cout << shape << ", ";
    };

    std::cout << "\n";

    std::cout << "Trying to undo...\n";
    canvas.undo();
    canvas.undo();
    canvas.undo();

    std::cout << "Null canvas shapes after undo:\n";

    for (auto shape : canvas.getShapes()) {
        std::cout << shape << ", ";
    };

    std::cout << "\n";

    return 0;
}
