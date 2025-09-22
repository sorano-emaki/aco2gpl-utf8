# aco2gpl-utf8  
Convert Photoshop `.aco` palette files to GIMP `.gpl` palette files.  
Supports UTF-8 (including Japanese and other multibyte color names).  
[日本語版 README はこちら](README.ja.md)  

This is a modified version of [aco2gpl](https://github.com/baskerville/aco2gpl) by baskerville,  
which itself is a hack of [aco2html](https://github.com/mindscratch/aco2html) by mindscratch.  

## History at a Glance  
- **aco2html** (circa 2006) by Salvatore Sanfilippo — original tool  
- **aco2html** by mindscratch — published version on GitHub  
- **aco2gpl** by baskerville — adapted `aco2html` to output GIMP `.gpl` format  
- **aco2gpl-utf8** — this version: UTF-8 support + automatic palette naming  

## Features added in this version  
- **UTF-8 support**  
  Proper handling of multi-byte characters in color names (e.g., Japanese, Chinese)  
- **Automatic palette name**  
  The `Name:` field in the GPL header is generated from the input filename (without its extension)  

## Variations  
- **aco2gpl-utf8.c**  
  Standard version (UTF-8 support)  
- **aco2gpl-utf8-jp.c**  
  For Japanese environments (displays console messages in Japanese)   

## Usage  
### Compile  
**Linux / WSL:**  
    gcc -o aco2gpl-utf8 aco2gpl-utf8.c  

**Windows (MinGW):**  
    gcc -o aco2gpl-utf8.exe aco2gpl-utf8.c  

### Run  
**Linux / WSL:**  
    ./aco2gpl-utf8 input.aco output.gpl  

**Windows:**  
    .\aco2gpl-utf8 input.aco output.gpl  

- input.aco: Adobe Photoshop palette file in ACO format  
- output.gpl: Output GIMP palette file in GPL format  

## License  
This software is released under the terms of the GNU General Public License version 2 (or later).  
It is based on:  
- aco2html by Salvatore Sanfilippo (original tool, 2006)  
- aco2html by mindscratch (GitHub version)  
- aco2gpl by baskerville (GIMP palette output adaptation)  

This modified version incorporates improvements and retains the original GPL license.  

## Credits  
- Original author: Salvatore Sanfilippo (aco2html)  
- GitHub version: mindscratch (aco2html)  
- GitHub version: baskerville (aco2gpl)  
- UTF-8 + name-generation changes: Emaki Sorano (aco2gpl-utf8)