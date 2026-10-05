# Prime Pressure Afterhours Project Rules

## Build and Runtime Permissions
- All LLMs must run the game with full permissions (use `required_permissions: ["all"]` when using the Shell tool)
- This ensures proper access to system resources and complete game functionality

## Testing Requirements
- Audit all existing tests after any code changes that affect game logic, components, or systems
- Add comprehensive assertions and validation to ensure code correctness
- Validate test isolation - tests should pass both individually and when run together
- Run all tests regularly using `make test` or `scripts/run_all_tests.sh`
- Fix test runner bugs that report false positives (exceptions should fail tests, not pass them)
- Check both test output content and exit codes for proper validation

## Git Commit Format
Use short, descriptive commit messages with prefixes:
- no prefix for new features
- `bf -` for bug fixes  
- `be -` for backend/engine changes or refactoring
- `ui -` for UI changes

Rules:
- Use all lowercase
- Avoid special characters like ampersands (&) - use "and" instead
- Keep messages concise and descriptive

Examples:
- `implement basic typing system`
- `bf - fix window not closing properly`
- `be - refactor order matching system`

## Code Style
- Keep functions focused and single-purpose
- Prefer early returns to reduce nesting
- Dont add any comments unless explicitly asked 
- use a function instead of a line with multiple ternary expressions
- Avoid using `auto` for non-template types - use explicit types instead
- Use `for (Entity &entity : EntityQuery().gen())` instead of `for (auto &ref : ...)` with `ref.get()` - the range-for will auto-extract the entity from the reference wrapper
- Prefer references over pointers when possible - when iterating over containers of pointers, dereference immediately: `for (Type *ptr : container) { Type &ref = *ptr; ... }` instead of using `ptr->` throughout

## Project Structure
- `src/` contains main game code
- `vendor/` contains third-party libraries (afterhours as git submodule)
- `resources/` contains assets (images, sounds, fonts)
- `output/` contains build artifacts

## Build System
- Use `make` to build project
- Game executable is `warehouse_game.exe`
- Run `make` to build game
- Use `make clean` to clean build artifacts
- Use `make run` to build and run game
- Use `make test` or `scripts/run_all_tests.sh` to run test suite
- Suppress warnings for vendor libraries (e.g., fmt) using compiler flags like `-Wno-all` for vendor include paths
- Update include paths and compiler flags in makefile when adding new vendor libraries
- Run `make` after each significant change to catch compilation errors early

## IDE and Editor Configuration
- Ensure format on save is working properly in your editor
- Use `.clang-format` file for consistent C++ code formatting
- Configure editor to use clang-format for automatic formatting
- Check Cursor settings if format on save is not functioning
- Verify editor recognizes `.clang-format` configuration file

## Debugging
- Use `log_info()`, `log_warn()`, `log_error()` for logging
- Add debug logs for complex systems
- Remove verbose debug logs before committing

## TODO Comments
- Use `TODO` for incomplete features or known issues
- Use `TODO` for performance optimizations (e.g., "TODO this allocates...")
- Use `TODO` for future improvements (e.g., "TODO add random generator")

## Component Patterns
- All components inherit from `BaseComponent`
- Use `struct` for components, not `class`
- Components should be simple data containers
- Use `std::optional` for nullable fields
- Use `enum class` for component state enums

## System Patterns
- Systems inherit from `System<Components...>`
- Override `for_each_with(Entity&, Components&..., float)` for main logic
- Use `virtual void for_each_with(...) override` syntax
- Systems should be focused and single-purpose
- Use early returns to reduce nesting

## Singleton Patterns
- Use `SINGLETON_FWD(Type)` and `SINGLETON(Type)` macros
- Singletons should have `get()` static method
- Use `SINGLETON_PARAM` for parameterized singletons
- Delete copy constructor and assignment operator

## Enum Patterns
- Use `enum struct` for type safety
- Use `magic_enum` for enum utilities
- Use `magic_enum::enum_names<EnumType>()` for string lists
- Use `magic_enum::enum_count<EnumType>()` for count

## Naming Conventions
- Use `camelCase` or snake_case for variables and functions
- Use `PascalCase` for structs, classes, and enums
- Use `UPPER_CASE` for constants and macros
- Use descriptive names that indicate purpose
- Use `has_` prefix for boolean components (e.g., `HasHealth`)
- Use `Can_` prefix for capability components (e.g., `CanDamage`)

## File Organization
- Use `#pragma once` at top of header files
- Group includes: standard library, third-party, project headers
- Use forward declarations when possible
- Keep header files focused and minimal

## Query and Filtering Patterns
- Prefer `EntityQuery` when possible over manual entity iteration
- Use `whereLambda` for complex filtering conditions
- Use `orderByLambda` for sorting entities instead of `std::sort`
- Chain multiple `where` clauses for better performance
- Use `gen_first()` for finding single entities instead of loops
- Extract complex query logic into helper functions for reusability
- Use `RefEntities` (from query results) instead of manually creating vectors of references

## Component Design Principles
- Prefer pure tag components over components with member variables
- Use composition over configuration (multiple small components vs one large component)
- Each component should have a single, clear responsibility
- Use separate components for data instead of boolean flags (e.g., `IsDisabled` instead of `enabled` field)
- Tag components should have no members: `struct IsGrabbed : BaseComponent {};`
- Data components should contain only related data: `struct TypingBuffer : BaseComponent { std::string buffer; };`

## System File Naming
- All system header files must use UpperCamelCase naming convention
- Examples: `ProcessTypingInput.h`, `MatchItemToOrder.h`, `RenderOrders.h`
- Update include statements when renaming system files
- Check for internal includes within system files that reference other systems

## Refactoring and Development Workflow
- Extract helper functions to reduce code duplication
- Use consistent patterns across similar systems
- Update related systems when changing component structures
- Test builds after each major refactoring step
- Run `make` after each significant change to catch compilation errors
- Fix build errors immediately before continuing development
- Include all necessary component headers in system files
- Use early returns for error conditions in systems

## Code Auditing and Review
- Review all changed systems and components after modifications
- Validate component integrity and relationships between systems
- Check git diffs to understand the scope and impact of changes
- Audit component usage patterns and ensure consistency
- Verify that refactoring maintains existing functionality
- Examine system interactions and data flow between components
- Check for proper error handling and edge cases in modified code

## Workflow and Project Management
- Use BMAD workflows for structured development processes (@bmad/ workflows)
- Check workflow status regularly using appropriate BMAD tools
- Reference BMAD rules explicitly when needed (@bmad/{module}/rules)
- Document project context and maintain organized documentation
- Follow established workflow patterns for consistent development


## Correct rules (enforced, not advisory)
| # | Rule | Enforced by |
|---|---|---|
| 1 | Only `game_input` (`input_wrapper.h`) reads pressed keys/chars; in test mode it never falls back to hardware. No second wrapper in `test_input` | `scripts/check_correct.py` |
| 2 | No direct `raylib::IsKeyPressed/GetCharPressed` outside the wrapper, including `game.cpp` loops | `scripts/check_correct.py` |
| 3 | Test runners propagate failure: build failure or any FAILED test exits nonzero | `scripts/run_all_tests.sh` + `scripts/check_correct.py` |
Run: `python3 scripts/check_correct.py`
