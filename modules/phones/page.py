"""Puts the page of the phones in a header, so that it goes inside the program: python page.py page.html phones_page.h"""
import pathlib
import sys

data = pathlib.Path(sys.argv[1]).read_bytes()
lines = ",\n".join(",".join(map(str, data[i : i + 32])) for i in range(0, len(data), 32))
pathlib.Path(sys.argv[2]).write_text(f"/** The page of the phones, from page.html. */\nstatic const unsigned char PHONES_PAGE[] = {{\n{lines}}};\n", encoding="utf-8")
