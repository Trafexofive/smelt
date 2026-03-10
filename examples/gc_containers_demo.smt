module main

import string

instance Person {
    str name
    int age
}

int main() {
    print("=== Instance Arrays Demo ===")
    
    // Array of instances
    people = [Person("Alice", 30), Person("Bob", 25)]
    
    // Access instances in array
    print("First person: {people[0].name}, age {people[0].age}")
    print("Second person: {people[1].name}, age {people[1].age}")
    
    // Array of primitives
    scores = [100, 200, 300]
    print("Scores: {scores[0]}, {scores[1]}, {scores[2]}")

    test[0][0] = 42
    print("Test: {test[0][0]}")
    
    store["exec"][0] = 42
    print("Test: {store["exec"][0]}")
    
    // Instance with array field
    team = Team("Dev Team", [Person("Carol", 35), Person("Dave", 28)])
    print("Team: {team.name}")
    print("Member 0: {team.members[0].name}")
    
    return 0
}

instance Team {
    str name
    Person[] members
}
