# NEXUS 008

The desktop contains the editor and the Web MIDI client. The phone is an optional remote control. It communicates with the desktop through a Python relay. The phone has no direct USB connection to the pedal.

## Explore without hardware

Open [desktop.html](desktop.html) in desktop Chrome. Leave MIDI permissions off. Try the working preset and library tools with synthetic data. The example CRUSH70 label is a name only. There are no model weights, cabinet files or saved pedal banks in the editor. Local library saves and JSON exports are separate from the pedal.

## Optional phone pairing

1. Use a trusted, isolated private network shared by the computer and phone. Use Python 3.9+ on the computer.
2. From this directory run `python3 -B REMOTE.py`, or run `START_REMOTE.cmd` on Windows. If automatic address selection fails, use `--ip` with the computer’s private LAN IPv4 address.
3. Open the **DESKTOP** link in Chrome on that computer. Open the **PHONE** link in the phone browser. Each link contains a different session credential. Keep both private. The phone starts in view-only mode and needs a current snapshot for controls to appear.
4. Stop with Ctrl+C in the relay window. This invalidates both links. Close the tabs afterward.

The relay uses unencrypted HTTP on loopback and a private LAN interface, normally port 8765. Anyone who can observe traffic could obtain a session credential. Never port-forward it, run it on shared Wi-Fi or post links, logs or screenshots containing keys. The relay does not provide transport encryption or user accounts.

## Before any live use

Keep monitoring muted and stop playing. Use one editor and one compatible device. Protect existing settings first. In **SYSTEM**, the desktop can discover ports, listen and request live state with Web MIDI SysEx permission. Check the selected slot, block layout and state on the device before arming. Keep remote control disarmed unless you intend to accept live commands.

An armed session can change bypass, supported parameters and chain order, or recall another preset. Recall can discard unsaved work. A readback failure can occur after a change was sent. Stop, disarm and inspect the device before attempting anything else. Disconnecting or closing a tab does not undo changes. A snapshot is not a full backup. Compatibility across firmware versions and physical phone operation remain unverified.

## Offline tests

Run from the repository root with Node.js 22+ and Python 3.10+. The first two checks require no extra packages.

~~~sh
node nexus/test_runtime.cjs
python3 -B nexus/test_relay.py
~~~

The runtime test builds a synthetic protocol reply. It checks eight bypass controls, parameter and chain readback, stale requests, mismatch handling and recall. The relay suite checks roles, validation, expiry and stale state.

For a browser smoke test, use an environment with Playwright available to Node and desktop Chrome installed.

~~~sh
python3 -B nexus/test_browser.py
~~~

This starts a loopback-only test server, disables Web MIDI in the browser context and uses a simulated eight-block pedal. It checks view-only behavior, an EQ command, disarming and layouts at 360, 390 and 430 pixels. No LAN pairing or real pedal is needed.

The desktop is self-contained. If editing the relay client, keep [remote.js](remote.js) and its inline copy in [desktop.html](desktop.html) synchronized. The runtime test checks both copies.
