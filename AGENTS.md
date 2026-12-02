# Goal of This Project

Build a small proof of concept for game development using a spec-driven approach.

Start with `Game.md` and follow the relevant specs it links to.
Apply basic object-oriented principles when implementing the spec.
Prioritize performance and memory safety.

## Globals

The project works with C++20 + SDL3.
Incorporate the best coding practices for these.
The first target is an executable for a macOS system.

When specs are implemented, the results go in the Output folder.

## Spec Formatting

Name each spec after its subject, such as `Something.md`.
Place related specs in a directory named for their parent subject, such as `Something/AThing.md`.

Write each short description on its own source line.
Keep lines short and group related descriptions in the same paragraph.
Separate groups with a blank line.

Use title case for all Markdown headings.
Capitalize principal words and the first and last words of each heading.

## Change Reporting

For each spec change, list the affected lines and link each section to its first changed line.
State expected behavior and acceptance checks precisely enough for review from the specs.
Summarize implementation changes and verification results.
List source code lines when the user asks to review the code.
