//
//  main.cpp
//  combined-patterns-4 / modifying the card generator program
//

#include <iostream>
#include <vector>

class Visitor {
public:
    virtual std::string handlePerson(const std::string& name, int age) = 0;
};

class Person {
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {};
    std::string accept(Visitor* v) { return v->handlePerson(name, age); };
};

class GreetingCardTemplate : public Visitor {
    std::string from;
protected:
    virtual std::string intro(const std::string& to) {
        return "Dear " + to + ",\n";
    }
    virtual std::string occasion() {
        return "Just writing to say hi! Hope all is well with you.\n";
    }
    virtual std::string closing(const std::string& from) {
        return "Sincerely,\n" + from + "\n";
    }
public:
    GreetingCardTemplate(const std::string& from) : from(from) {};
    ~GreetingCardTemplate() {};
    std::string generateCardFor(Person* person) {
        return person->accept(this);
    }
    std::string handlePerson(const std::string& name, int age) {
        return intro(name) + occasion() + closing(from);
    }
};

class BirthdayCardTemplate : public GreetingCardTemplate {
protected:
    std::string occasion() override {
        return "Happy birthday!! Hope you have a wonderful day and lots of cake.\n";
    }
public:
    BirthdayCardTemplate(const std::string& from) : GreetingCardTemplate(from) {};
};

class NewYearsCardTemplate : public GreetingCardTemplate {
protected:
    std::string intro(const std::string& to) override {
        return to + "!!!\n";
    }
    std::string occasion() override {
        return "Happy New Years!!!! See you at the gym tomorrow!\n";
    }
public:
    NewYearsCardTemplate(const std::string& from) : GreetingCardTemplate(from) {};
};

class GreetingCardGenerator {
    GreetingCardTemplate* temp;
    std::vector<Person*> people;
public:
    void addPerson(Person* person) { people.push_back(person); };
    void setTemplate(GreetingCardTemplate* newTemp) { temp = newTemp; };
    std::vector<std::string> createGreetingCards() {
        std::vector<std::string> cards;
        for (auto person : people) {
            cards.push_back(temp->generateCardFor(person));
        }
        return cards;
    }
};

int main() {
    Person person1("John", 40);
    Person person2("Joan", 80);
    Person person3("Brenda", 25);

    BirthdayCardTemplate birthday("Bob");
    NewYearsCardTemplate newYear("Penelope");
    GreetingCardGenerator generator;
    generator.addPerson(&person1);
    generator.addPerson(&person2);
    generator.addPerson(&person3);

    generator.setTemplate(&birthday);
    for (auto card : generator.createGreetingCards()) {
        std::cout << card << "\n";
    }

    generator.setTemplate(&newYear);
    for (auto card : generator.createGreetingCards()) {
        std::cout << card << "\n";
    }

    return 0;
}
