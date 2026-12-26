FOODLOOP MERGED STARTER PROJECT
================================

This is a clean, unified Qt Widgets / C++17 starter project based on the uploaded donor and recipient/dashboard work.

IMPORTANT:
- The uploaded donor and recipient code were reviewed, but not copied unchanged because their data structures do not match.
- This version provides one shared FoodItem / Recipient / Distribution data model.
- Donor, recipient, dashboard, expiry sorting, matching, and basic text-file persistence are connected.
- This is a starter integration, not a claim that it has been compiled or tested on your laptop. Build it in your Qt Creator environment and report any exact error output.

OPEN:
1. Extract this folder somewhere such as C:\Users\<you>\Documents\FoodLoop_Merged_Project.
2. Open Qt Creator.
3. Choose File > Open File or Project.
4. Select foodloop.pro.
5. Configure with the Desktop Qt 6.12.1 MinGW 64-bit kit shown in Amaan's project.
6. Build (Ctrl+B), then Run (Ctrl+R).

DATA:
- foodloop_data.txt is created in the application's working directory after saving.
- The app loads this file on startup.
- Back up this file if you want to retain test data.

MATCHING RULE:
- A recipient's requested category must match the donated food category.
- Recipient category "Any" accepts any category.
- Food is allocated earliest-expiry-first.
- Expiry earlier than today's date is not eligible; today's expiry date remains eligible for that day.
- Partial allocation is supported.

NEXT IMPROVEMENTS TO DISCUSS/TEST:
- Add a dedicated distribution history tab/table.
- Decide whether "expiring soon" means 2 or 3 days with the instructor.
- Improve contact validation to match the team's agreed format.
- Add edit/delete functions only if required by the instructor.
- Test all edge cases and persistence before submission.

The original member ZIP files are not modified.
