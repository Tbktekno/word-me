# Lembar 2.1

An English-language word processor for Linux Mint 22.x on AMD64. Rust handles file operations, text comparison, mail merge and spelling. Qt 5 and C++ provide the editor, ribbon and printing.

![Home ribbon](preview.png)

## Installation

Download the [Debian package](lembar_2.1_amd64.deb). In the download directory, run

```bash
sudo apt install ./lembar_2.1_amd64.deb
lembar
```

This upgrades earlier Lembar versions. Run `sudo apt remove lembar` to uninstall. From the source directory, try `lembar Banda.html` to open the sample document.

## Editing

- **File** opens recent documents and templates for reports, business letters, meeting minutes and resumes. Lembar stores up to 12 recent paths locally.
- **Home** includes text styles, lists and paragraph formatting. Press Alt+Q to search for commands or text, Ctrl+H to replace text and Ctrl+F1 to collapse the ribbon.
- **Insert** adds tables, pictures, links, dates, symbols, headers, footers and page numbers. Press Ctrl+Enter for a page break. **Draw** inserts sketches as PNG images.
- **Design** changes heading colors. **Layout** sets paper size, orientation, uniform margins and paragraph spacing.
- **References** builds a static table of contents from headings. Regenerate it after editing headings.
- **Mailings** replaces the {{name}} field with one name per line. Save the template first. The merge replaces the editor contents and can be undone.
- **Review** compares paragraphs with the original text or a baseline you set during the session. It ignores formatting changes. Inline comments appear in print. Spelling uses Hunspell dictionaries in /usr/share/hunspell and defaults to US English.
- **View** controls the ruler, navigation pane, zoom, Focus mode and print preview. Press Esc to leave Focus mode.

![Insert ribbon](insert.png)

## Saving and exporting

Use HTML as your working format. Ctrl+S saves the document. Optional AutoSave writes HTML every 30 seconds. Use Ctrl+Shift+S and enter a .docx, .odt or .txt extension to export a copy. Ctrl+P opens printing. Export PDF preserves the page layout.

Open trusted documents only. Pandoc can read external resources during conversion. Keep original files because conversion may change images, comments, styles, layout, headers and footers. Live collaboration, author-specific revision tracking, macros and Microsoft 365 sync are unavailable.

## Build and test

Use Rust 1.85, g++, qtbase5-dev, libqt5svg5, libhunspell-1.7-0, hunspell-en-us, dpkg-dev, pandoc, poppler-utils and fonts-liberation.

```bash
bash test.sh
bash build.sh
```

The build writes the installer to the parent directory. Tests run offscreen on Debian 13. Lucide 0.468.0 icons are distributed under the included [ISC and MIT licenses](pkg/usr/share/doc/lembar/copyright).
