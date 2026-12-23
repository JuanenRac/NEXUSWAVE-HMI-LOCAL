# Simulator

`screens/` builds the real screen (`main/ui.cpp`, LVGL 9) for a computer and feeds it made-up data. It checks that no order leaves without two touches and permission, and draws every page in the eight languages and the status page in every theme. The workflow "Screen pictures (simulator)" runs it; the pictures of `docs/screenshots` come from it. It does not talk to a server and it is not the board.
