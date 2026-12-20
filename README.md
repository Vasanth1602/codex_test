# Cipher Cove

A solo mystery game with twenty story puzzles, seven explorable locations, five endings, daily challenges and weekly mysteries. There is no timer.

[Download the offline game](https://github.com/Vasanth1602/codex_test/raw/refs/heads/main/downloads/Cipher-Cove-offline.html) · [Watch the entrance without spoilers](media/Cipher-Cove-entrance.mp4)

![The first puzzle, a lighthouse door with a brass combination lock and a handwritten clue](media/Cipher-Cove.png)

## First-person PC game

[The Last Watch](Lighthouse/README.md) connects the lighthouse, shore, village, Marlin, clocktower, tunnel, archive, vault, glasshouse and observatory in one walkable 3D world. Steer the lighthouse beam, board the ship, play the bells and drain the flooded stacks. The PC edition includes two endings, a standalone C++ renderer and an Unreal Engine 5.5 project.

[See the 3D locations](Lighthouse/Harbour.jpg) · [Controls and save locations](Lighthouse/PLAY.txt) · [Build instructions](Lighthouse/README.md#rebuild-the-standalone-edition)

[Security and download verification](SECURITY.md) · [Desktop release procedure](Lighthouse/RELEASE.md)

## Play the browser edition

Download the [single-file edition](downloads/Cipher-Cove-offline.html) and open the saved HTML file in your browser. On GitHub, use **Download raw file** if you see the source code instead of the download.

Serve the contents of `dist/` from any static web host or open `dist/index.html` in a modern browser with JavaScript enabled. Run `node offline.cjs` to embed the art, scripts and fonts in one portable `Cipher-Cove.html` file. No build tools or external services are required for play.

Turn the brass dials by tapping their chevrons, swiping, or typing the digits. Use the arrow keys to change or move between digits. Select two tiles to swap them. The Casebook contains your notes, evidence and explanations of solved puzzles. Each Hint gives one nudge at a time, with a separate option to reveal the answer.

Solve the first lock to step through the lighthouse door. Tap the glowing spot on the desk or select Inspect desk to start the second puzzle. Skip walk or Escape takes you straight to the study. Turn Animations off in Settings to skip motion automatically. Revisit the scene through Casebook → Replay entrance without changing your saved answers or daily score.

Progress and notes are stored in localStorage on this browser and origin. Clearing browser data removes the save. Some browsers restrict persistence for local files or in private browsing. To move devices or back up your game, copy your code from Settings → Transfer progress. Importing replaces the receiving browser’s current progress after confirmation. Keep the code private because it contains your notes.

## Choices and endings

At the end of each case, choose **Continue story** to speak with Iris, Finn, Kit or Ada. Your first three decisions shape the rescue effort and your last reply determines how the story ends. Visit **Casebook → Decisions** to review your choices or catch up on conversations from an older save.

After solving all twenty puzzles, replay the conversations from **Decisions** to discover the other endings. Replaying keeps your discoveries, earned endings, rank and puzzle scores. If you step away during a replay, pick up at the next conversation in **Decisions**.

Two optional locations hide the evidence for a fifth ending. After five story puzzles, open **Explore → Places** and visit the salt glasshouse. The tide observatory unlocks after ten puzzles. Inspect the three clues at each location and try the journal and telegraph. Collect both pieces of evidence to unlock an extra reply in the last conversation.

Select your rank in the Casebook to see twelve achievements and what you still need for each one. Every three medals earn a promotion. The five ranks run from Shore scout to Keeper of the Cove.

## The lost logbook

Select **Explore** on the first screen to search the shore. The keeper’s study, the navigator’s cabin, the bell chamber and the flooded stacks open as you solve the story. Each room has four labelled objects to inspect. Select a marker again to return to the room description. Look for signals, examine objects and try the mechanisms. The gold button continues the main story at any time.

Open **Inventory** to inspect your finds. Select two objects and choose **Combine** to assemble a tool. A tool can reveal an action at another object, sometimes in another room. **Places** revisits any unlocked location. Use **?** for the next lead or **Casebook → Inventory** to review the evidence during a puzzle.

Recovering the logbook adds a passage to the ending. The shore has a separate keepsake. Exploration is optional and has no effect on daily difficulty or streaks. Older saves unlock rooms based on story progress. The transfer code includes your finds and unfinished room sequences.

Room ambience follows the sound setting. The animation setting covers the weather, lighting and item effects. All sound and light clues also have text equivalents.

## Weekly mystery

Select **Weekly** to investigate a three-part mystery. Reconstruct the watch list from four names, locate a locker using distances on a grid, then use both answers to identify the witness. Each step has a hint. Select a name a second time to remove it from the watch list.

A new puzzle set arrives every Monday at local midnight. Eight short stories rotate, with puzzles generated from the week’s date. The case works offline and saves your place until the next week. A solved case counts once and can be reviewed for the rest of that week. Playing never changes daily difficulty, streaks or the current story answer.

## Daily brain challenge

Select Daily to play a puzzle for your local calendar date. Select Story to resume the saved investigation. When you first open a daily puzzle, the game locks its difficulty for the rest of that day. A new challenge appears at local midnight. Use the pencil in the header for a plain-text copy of the current clue and your notebook.

New players start at level 2 of 5. The game tracks a score between 0 and 8. Every two points raise the level. A first-try solve without help adds two points. Using one hint or making one distinct mistake adds one point. Two distinct mistakes or two hints keep the score steady. Viewing the full solution or making three distinct mistakes costs two points. Both story and daily solves count. Changing dials, thinking time, and repeating the same incorrect submission have no additional cost.

Older saves only recorded hints. The game uses the last four completed puzzles conservatively, granting at most one point per puzzle during migration. The daily streak, difficulty, and current daily puzzle travel with your transfer code.

## Development

After editing the game, run `node offline.cjs downloads/Cipher-Cove-offline.html` to refresh the downloadable copy.

- `dist/cases.js` contains the story, clues, hints and answers. Reading it reveals the solutions.
- `dist/daily.js` generates the daily flags, weighing, map, lantern and lock puzzles.
- `dist/story.js` contains character dialogue, endings and achievements. `dist/weekly.js` generates the weekly case. `dist/story.css` styles the new locations, decisions and weekly puzzles.
- `dist/entrance.js` projects the door, masonry and room through one moving camera and synthesizes hinge and footstep sounds.
- `dist/rooms.js` defines the rooms, object interactions, soundscapes, inventory recipes, and save validation. `dist/rooms.css` places the controls on each illustration.
- `dist/game.js` draws the puzzle controls, plays sound effects and handles saving.
- `dist/game.css` controls the layouts. The bundled fonts include their licenses in `dist/assets/fonts/`.
- `node test/logic.cjs` checks the answers, including an exhaustive search for the ordering, code, lamp and crossing puzzles.
- After generating the offline file, run `node test/offline.cjs` with Playwright and Chromium installed. Set `CHROMIUM_PATH` if Chromium is outside /usr/bin/chromium. Run `node test/daily.cjs` to check a year of daily puzzles at all five levels and `node test/daily-browser.cjs` to check transfers, scoring, midnight and the fallback note. The browser test renders the document in memory with a storage test double and completes all puzzles at desktop and phone sizes.
- Run `node test/entrance.cjs` on the generated offline file to check the first walk, skipping, reduced motion, reloads and replay from both story and daily puzzles.
- Run `node test/rooms.cjs` to exercise the original 20 objects, combining evidence, travelling between rooms, the extra ending, and save compatibility on desktop and phone.
- Run `node test/weekly.cjs` to verify that each stage has exactly one solution across 520 weeks.
- Run `node test/story.cjs` to check the eight new objects, both mechanisms, all five endings, medals, weekly progression, Monday rollover and save compatibility.
