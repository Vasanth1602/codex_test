# Cipher Cove

A solo mystery game with four illustrated locations and twenty handcrafted puzzles. There is no timer. Each solution unlocks the next lead.

[Download the offline game](https://github.com/Vasanth1602/codex_test/raw/refs/heads/main/downloads/Cipher-Cove-offline.html) · [Watch the entrance without spoilers](media/Cipher-Cove-entrance.mp4)

![The first puzzle, a lighthouse door with a brass combination lock and a handwritten clue](media/Cipher-Cove.png)

## Play

Download the [single-file edition](downloads/Cipher-Cove-offline.html) and open the saved HTML file in your browser. On GitHub, use **Download raw file** if you see the source code instead of the download.

Serve the contents of `dist/` from any static web host or open `dist/index.html` in a modern browser with JavaScript enabled. Run `node offline.cjs` to embed the art, scripts and fonts in one portable `Cipher-Cove.html` file. No build tools or external services are required for play.

Turn the brass dials by tapping their chevrons, swiping, or typing the digits. Use the arrow keys to change or move between digits. Select two tiles to swap them. The Casebook contains your notes, evidence and explanations of solved puzzles. Each Hint gives one nudge at a time, with a separate option to reveal the answer.

Solve the first lock to step through the lighthouse door. Tap the glowing spot on the desk or select Inspect desk to start the second puzzle. Skip walk or Escape takes you straight to the study. Turn Animations off in Settings to skip motion automatically. Revisit the scene through Casebook → Replay entrance without changing your saved answers or daily score.

Progress and notes are stored in localStorage on this browser and origin. Clearing browser data removes the save. Some browsers restrict persistence for local files or in private browsing. To move devices or back up your game, copy your code from Settings → Transfer progress. Importing replaces the receiving browser’s current progress after confirmation. Keep the code private because it contains your notes.

## Daily brain challenge

Select Daily to play a puzzle for your local calendar date. Select Story to resume the saved investigation. When you first open a daily puzzle, the game locks its difficulty for the rest of that day. A new challenge appears at local midnight. Use the pencil in the header for a plain-text copy of the current clue and your notebook.

New players start at level 2 of 5. The game tracks a score between 0 and 8. Every two points raise the level. A first-try solve without help adds two points. Using one hint or making one distinct mistake adds one point. Two distinct mistakes or two hints keep the score steady. Viewing the full solution or making three distinct mistakes costs two points. Both story and daily solves count. Changing dials, thinking time, and repeating the same incorrect submission have no additional cost.

Older saves only recorded hints. The game uses the last four completed puzzles conservatively, granting at most one point per puzzle during migration. The daily streak, difficulty, and current daily puzzle travel with your transfer code.

## Development

After editing the game, run `node offline.cjs downloads/Cipher-Cove-offline.html` to refresh the downloadable copy.

- `dist/cases.js` contains the story, clues, hints and answers. Reading it reveals the solutions.
- `dist/daily.js` generates the daily flags, weighing, map, lantern and lock puzzles.
- `dist/entrance.js` projects the door, masonry and room through one moving camera and synthesizes hinge and footstep sounds.
- `dist/game.js` draws the puzzle controls, plays sound effects and handles saving.
- `dist/game.css` controls the layouts. The bundled fonts include their licenses in `dist/assets/fonts/`.
- `node test/logic.cjs` checks the answers, including an exhaustive search for the ordering, code, lamp and crossing puzzles.
- After generating the offline file, run `node test/offline.cjs` with Playwright and Chromium installed. Set `CHROMIUM_PATH` if Chromium is outside /usr/bin/chromium. Run `node test/daily.cjs` to check a year of daily puzzles at all five levels and `node test/daily-browser.cjs` to check transfers, scoring, midnight and the fallback note. The browser test renders the document in memory with a storage test double and completes all puzzles at desktop and phone sizes.
- Run `node test/entrance.cjs` on the generated offline file to check the first walk, skipping, reduced motion, reloads and replay from both story and daily puzzles.
