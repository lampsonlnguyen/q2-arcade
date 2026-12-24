# Languages

Arcade shows the language Q2 Pod is set to (System settings → Language). It has no setting of its own, and it
carries its own translations. A language it has no file for is shown in English.

- `<code>.tsv`: the translations. A first line `# <name>`, then `key<TAB>English<TAB>translation`.
- `texts.txt`: the English texts, the largest size of each and the width it must fit, and `menu` for a name in the
  list that Q2 Pod draws.
- `<code>.q2l`: both compiled with the glyphs they need. `<code>.menu`: the names in the list, as plain text. Only
  these two go on the card.

To correct a translation, edit its `.tsv` and run `python3 tools/langpack.py build <code>` (Pillow with Raqm;
arabic-reshaper and python-bidi for Arabic; the fonts named in the script). `make check` fails while a `.q2l`
is out of date or a text doesn't fit.

Glyphs are drawn from Liberation Sans and Noto Sans CJK (SIL Open Font License 1.1), Loma
(TLWG, GPL with font exception) and DejaVu Sans (Bitstream Vera licence). Common words are from the
[q2-langs](https://github.com/lampsonlnguyen/q2-langs) pack.
