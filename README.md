# Last Done

A Pebble watchapp for answering “When did I last do that?” It keeps one last-done timestamp for each of three tasks on the watch.

Use Up and Down to select a task. Press Select to log it, or hold Select to undo its latest log. Rename the three tasks in the Pebble phone app. Logging works offline.

## Build

From the project root, run the commands below with the Pebble SDK installed.

```sh
cd watchface
npm ci
pebble build
```

The installable bundle is written to `watchface/build/watchface.pbw`.
