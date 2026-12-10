# Qualification index

laboratory-results.json is the current laboratory UI evidence. Run: node tests/protocol.mjs; node tests/presentation.mjs; python3 tests/browser.py --out /tmp/lab-browser-fresh; python3 tests/presentation.py --out /tmp/lab-presentation-fresh; python3 tools/gen_lab_tokens.py --verify. Browser tests require Playwright/Pillow/Chromium; running the review package needs only Python3 and a browser.

The other original result/preservation/publication JSON files and baseline-v15a-README.md are retained historical V1.5a evidence. They are not freshly verified claims about unavailable old worktrees or the original24-file manifest. No missing V1.4 firmware is reconstructed.

Browser runs use explicit headless/no-sandbox functional-test mode. Native concepts are original static references, not firmware/framebuffer proof. The valid read-only-ready presentation state is fixture-tested; invalid bridge behavior is browser-tested, not a live simulator handshake. The unchanged read-only module/backup/protocol blocks are byte-compared against the exact parent.
