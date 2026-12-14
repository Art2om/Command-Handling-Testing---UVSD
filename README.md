Current notes for implementation:
- [x] Consider switching to a message queue instead of a flag for the command handling task.
- [ ] ~~Needs to handle command parsing even if the commands flow without idles in between.~~ [Changed due to hardware constraints.]
- [ ] Implement the actual command interpretation based on packet contents.
- [ ] If the command handling task is blocked by a higher priority task, then we need a way to stop command overflow; potentially UART hardware control flow.
