# Matrix Client

Version 0.1b. A [Matrix](https://matrix.org) chat client for KolibriOS, written in FASM.
It uses the [Client-Server API v3](https://spec.matrix.org/latest/client-server-api/).

---

## Features

**Account**
- Log in with username and password; errors are shown under the Login button.
- Logs out on exit, so the session doesn't stay open on the server.

**Rooms**
- Joined rooms, most recently active first.
- Join by room ID or alias; leave a room.
- Unread count per room, red when you are mentioned.
- Rooms where you can't post say so instead of showing the input box.

**Messages**
- History with automatic loading of older messages.
- Sender names in a fixed colour per user; timestamps, "(edited)", deleted messages and emotes.
- Messages are sent in the background and in order. A failed one is marked "not sent".
- Right-click a message to copy, reply, edit or delete it.
- Replies show the message they answer.
- Mentions are highlighted; mentions of you in red.
- Clickable links open in WebView.
- A system notification for mentions while the window is inactive.

**Files**
- File cards with an icon by type, the name and the size.
- Download: Save dialog, asks before replacing a file, shows progress, can be cancelled.
- Send: File button, confirm the name, size and room, progress on the message, can be cancelled.
- Sent as image, audio, video or file, by extension; the server's size limit is respected.
- Files are streamed to and from disk, so their size is not limited by memory.
- Asks before closing while transfers are running.

**Text and formatting**
- UTF-8 text in Latin, Greek, Cyrillic and Armenian; line breaks are kept.
- Markdown in received messages: bold, code, strikethrough and links.
- Sent messages carry both plain text and HTML, so other clients show the formatting.

**Interface**
- Follows the system colour theme, light or dark.
- Resizable window that also fits 800x600.
- Enter confirms, Esc closes a dialog or cancels an edit or reply, Tab moves between the login fields.

**Background work**
- Sync, history, messages and file transfers run in their own threads, so the window never waits on the network.
- Sync errors are shown above the chat and retried.
- All threads stop cleanly on exit. If logging out takes a while, the window says so, and closing it again quits at once.

---

## Limitations

- Unencrypted rooms only; encrypted rooms are not shown.
- Characters outside the system font (emoji, CJK) show as a box.
- Up to 100 rooms.
- KolibriOS has no time zone setting: the offset is taken from the server's clock.

---

## Future Improvements

- Show other clients' HTML formatting (`formatted_body`).
- End-to-end encryption.
- Smooth, pixel-based scrolling.
