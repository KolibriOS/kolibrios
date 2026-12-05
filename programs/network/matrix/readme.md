
# Notes

Version - 0.1b

The current version of Matrix Client application (v0.1b) is using the Matrix Client-Server API v3. See [spec](https://spec.matrix.org/latest/client-server-api/) for more information. 

---

## Features

**Account**
- Login with username/password; errors shown below the Login button.
- Filter uploaded on login so `/sync` only sends renderable events.
- Logout (invalidates access token) on exit.

**Rooms**
- Displays all joined rooms, most recently active first (sorted once at login).
- Join a room; accepts room IDs and aliases.
- Leave a room.
- Unread count per room (red when mentioned); opening a room marks it as read.
- Users are unable to post in rooms without permission
- Up to 100 rooms; a notice is shown when the limit is reached.

**Messages**
- Read history; browse old messages via pagination.
- Auto-pagination for Sparse rooms.
- Display Sender names, if available ( fallback to MXID ).
- Sender colour is deterministic per MXID.
- Metadata: Timestamps, " (edited)" markers, "[message deleted]" for redactions.
- Attachments are shown as "[file] name", emotes as "* text".
- Messages go out in the background, in order; each shows dimmed until sent. A failed one goes back into the input box if it's empty, otherwise it is marked "not sent".
- Right-click a message to copy its text (characters CP866 doesn't have are copied as "?"), to reply to it (the person you reply to is notified), or to edit (if allows) or delete it if it's yours.
- Click a link to open it in WebView.
- A mention shows a system notification while the window is inactive.

**UI**
- Follows the system colour theme, light or dark.
- Resizable window.

**Keyboard Shortcuts**
- Enter key to perform primary action.
- Tab key to focus inputs. (currently works for login inputs)
- Esc key to close a dialog.

**Text**
- Incoming text (UTF-8) is drawn with the kernel's UTF-8 font: Latin, Greek, Cyrillic and Armenian. Characters outside the font (emoji, CJK, curly quotes, long dashes) show as a box.
- Typed text (CP866 from the keyboard) is converted to UTF-8 when sending messages, logging in and joining rooms.
- Line breaks in received messages are kept.

**Formatting**
- Inbound: plain `body` scanned for markdown -  bold, code, strikethrough, bare URLs. Word wrap respects styles.
- Outbound: messages converted to both `body` and `formatted_body`
  (HTML) so other clients get formatting.

**Threads**
- Sync worker and pagination worker; UI never blocks on network.
- Both workers shut down cleanly on exit.
- Sync errors are shown above the chat and retried with backoff.

---

## Future Improvements

**Text**
- Inbound `formatted_body` HTML parser is needed to show other clients's rich formatting.

**Messages**
- UI for editing or deleting your own messages.
- Show replies, and open or download attachments.
- E2EE support (Currently, this app supports unencrypted rooms only; encrypted rooms are not shown ).

**Scrolling & timing**
- As of now, timestamps show UTC until the first fresh event arrives and offset is inferred from a live message, since there's no way to read the system's UTC offset directly.
- Pixel-based scrolling would be nice for smooth scrolling.