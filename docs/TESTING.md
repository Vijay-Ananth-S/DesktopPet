# Release test checklist

Automated: `scripts\test.bat` (unit tests for rotation, taps, sync, storage,
settings, assets). CI repeats them on every push.

Manual checks on Windows before tagging a release. Use `scripts\run.bat`,
which rotates every 10 s and uses a temporary data folder.

### Pet
- [ ] Background is transparent (no box around the pet); no title bar
- [ ] Pet stays above other windows; clicking it doesn't steal focus from the app you're typing in
- [ ] Clicking a transparent area next to the pet reaches the window behind it
- [ ] Pet can be dragged; a drag is never treated as a tap
- [ ] Eyes follow the mouse while awake; blinking happens occasionally
- [ ] 1 tap opens the notepad + To-Do panel; 2 taps sleep/wake; 3 taps quit
- [ ] Sleeping: curled pose, floating z's, no eye tracking
- [ ] Characters change every 10 s (5 min without `--rotation-seconds`) with a fade, through all 5 and back to the first
- [ ] A sleeping pet changes character and stays asleep
- [ ] Turning off "Change character every 5 minutes" stops rotation; choosing a character switches at once
- [ ] Character changes don't interrupt typing in the notepad

### Notepad and To-Do
- [ ] Typing lines creates tasks; editing a line edits its task (tick stays); deleting a line deletes the task
- [ ] No duplicates after lots of editing
- [ ] Tick/untick updates Completed, Pending and Progress %
- [ ] Double-click edit in the panel updates the notepad line; Delete removes the line
- [ ] Closing the notepad leaves the To-Do panel and pet running

### Persistence
- [ ] Quit and restart: notes, tasks, ticks, character, auto-rotate setting, sleep state and window positions are restored
- [ ] Replace `notes.db` with a junk file: app starts, warns, keeps `notes.db.corrupt-*`

### Packaging (on a clean PC or VM without Qt/VS)
- [ ] `py -m pip install <wheel>` then `desktoppet` starts the pet
- [ ] Upgrading to a newer wheel keeps existing notes
- [ ] Portable zip runs by double-clicking `desktoppet.exe`
