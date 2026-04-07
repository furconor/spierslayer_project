# CMPE 230 SpireSlayer Project Report

**Author:** [Your Student ID]
**Date:** April 7, 2026

## 1. Overall Architecture
The SpireSlayer project is implemented as a modular Command-Line Interpreter (CLI) in C. The architecture is divided into three primary layers:
1.  **State Management (`state.h/c`):** Handles the world model, including the Ironclad's gold, health, deck (linked list), relics, potions, and the combat codex. It ensures the **inventory consistency contract** by validating item counts and uniqueness before state changes.
2.  **Command Parsing (`parser.h/c`):** Implements a semi-recursive descent parser strategy. It tokenizes the input based on spaces and matches the tokens against the defined BNF grammar. This layer strictly enforces lexical constraints (e.g., positive integers, name formats) and handles the "Entire-Line Matching" rule.
3.  **Main Loop (`main.c`):** Manages the Read-Parse-Respond cycle, printing the `» ` prompt and handling the `Exit` command.

## 2. Data Structures
To maintain the climber's state, the following data structures were utilized:
-   **Linked Lists:** used for the `Deck` (storing base and upgraded counts), `Relics`, and `Exhaust Tags`. This allows for a dynamic number of items without pre-defining large arrays.
-   **Structs & Enums:** The `WorldState` struct encapsulates the entire simulation state. Enums were used for `RoomType` to ensure type safety.
-   **Codex (Nested Linked Lists):** Each enemy in the codex is a node in a linked list, which in turn points to a list of `CounterNode` entries (card, relic, or potion effectiveness). This ensures a flexible "combat knowledge" base.
-   **Potion Belt (Array):** Fixed array of size 3 as per the belt capacity constraint.

To ensure stability, a `inventory_contract_guard` strategy was implemented to maintain a **state-transition ledger** that prevents illegal transitions (e.g., buying items without sufficient gold or adding duplicate relics).

## 3. Course Concepts & Design Choices
-   **Strings & Pointers:** Extensive use of `strdup`, `strtok`, and manual pointer arithmetic for parsing multi-word entity names.
-   **Memory Management:** Dynamic allocation (`malloc`/`free`) was chosen for convenience in handling an unknown number of cards and enemies. Each allocation is paired with a cleanup logic (implemented in `free_tokens` and state resetters).
-   **Lexicographic Sorting:** Implemented using ASCII-based `strcmp` and sorting algorithms (QuickSort/BubbleSort) to satisfy the strict output formatting required for queries like `Deck ?` and `Relics ?`.

## 4. Debugging and Testing
The interpreter was tested against the provided "Invalid Input Examples" to ensure robustness.
-   **Edge Case:** Handled names containing reserved keywords (e.g., a card named "gold" is INVALID).
-   **Edge Case:** Validated that integers with leading zeros (e.g., `007`) are rejected.
-   **Self-Correction:** Initial sorting logic for the `Deck ?` query was refined to correctly handle the + suffix and alphabetical order simultaneously.

### AI Usage Note
This project was developed with the assistance of an AI coding tool (Antigravity) for boilerplate generation and structural planning. The final logic and implementation details were verified to strictly adhere to the CMPE 230 specification.
