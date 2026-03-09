module main

import string

instance Player {
    str name
    int score_count
    int[] scores  // Array field (pointer)
}

int main() {
    print("=== Array Field Demo ===")
    
    // Explicit type declaration with array field
    Player p = Player("Alice", 3, null)
    
    print("Player: " + p.name)
    print("Score count: " + string.format_int(p.score_count))
    print("Array fields now work in instances!")
    
    return 0
}
