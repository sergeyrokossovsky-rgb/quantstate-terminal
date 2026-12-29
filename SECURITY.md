# Security

**Report a vulnerability** to support@quantstate.pro with the word *security* in the subject, or through [private reporting](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/security/advisories/new). Please do not open a public issue. We answer within three working days.

Useful to include: version (Settings, About), system, steps, and what an attacker would gain. Never send exchange keys, passwords or access keys: we do not need them and never ask for them.

## What to expect from the terminal

- Exchange keys are stored encrypted on your computer and are locked by a master password that only you know.
- A key that can withdraw money is refused on every connection. The program has no command for a withdrawal.
- Orders are sent by a separate process; another program cannot connect to its channel.
- Updates are installed only with a valid signature of QuantState.
- Official files come only from this page and from [terminal.quantstate.pro](https://terminal.quantstate.pro/download?f=github). Compare the checksum with `SHA256SUMS.txt`.

Supported version: the latest release.
