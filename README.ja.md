# aco2gpl-utf8-jp  
Photoshopのカラーパレットファイル（`.aco`）をGIMPのパレットファイル（`.gpl`）に変換するツールです。  
UTF-8に対応で日本語を含むマルチバイト文字の色名も正しく扱えます。  
[English README is here.](README.md)  

このプログラムは  
[aco2gpl](https://github.com/baskerville/aco2gpl) by baskervilleの改変版です。   
[aco2gpl]は  
[aco2html](https://github.com/mindscratch/aco2html) by mindscratchの改変版です。  

## 改変履歴  
- **aco2html** (2006年頃) Salvatore Sanfilippo 作成 — オリジナルツール  
- **aco2html** by mindscratch — GitHub公開版  
- **aco2gpl** by baskerville —「`aco2html`」をGIMP「`.gpl`」形式出力用に改変  
- **aco2gpl-utf8** — 本バージョン：UTF-8対応＋自動パレット命名機能  

## このバージョンで追加された機能  
- **UTF-8 サポート**  
  カラー名におけるマルチバイト文字（例：日本語、中国語）の処理  
- **自動パレット名**  
  GPLヘッダーの`Name:`フィールドが入力ファイル名（拡張子を除く）から生成  

## バリエーション  
- **aco2gpl-utf8.c**  
  標準版（UTF-8対応）  
- **aco2gpl-utf8-jp.c**  
  日本語環境向け（日本語のコンソールメッセージ表示）  

## 使い方  
### コンパイル  
**Linux / WSL:**  
    gcc -o aco2gpl-utf8 aco2gpl-utf8-jp.c  

**Windowsネイティブ環境 (MinGW など):**  
    gcc -o aco2gpl-utf8.exe aco2gpl-utf8-jp.c  

### 実行  
**Linux / WSL:**  
    ./aco2gpl-utf8 input.aco output.gpl  

**Windowsネイティブ環境:**  
    .\aco2gpl-utf8 input.aco output.gpl  

- input.aco: 変換するAdobe Photoshopパレットファイル（.aco）  
- output.gpl: 出力するGIMPパレットファイル（.gpl）  

## ライセンス  
本ソフトウェアは GNU General Public License version 2 (or later) の条件に基づいて公開されています。  
本ソフトウェアは以下を基にしています。  
- aco2html by Salvatore Sanfilippo (オリジナルツール、2006年)  
- aco2html by mindscratch (GitHub版)  
- aco2gpl by baskerville (GIMPパレット出力対応版)  

この改変版は改良点を組み込みつつ、元のGPLライセンスを保持しています。  

## クレジット  
- オリジナル版: Salvatore Sanfilippo (aco2html)  
- GitHub版: mindscratch (aco2html)  
- GitHub版: baskerville (aco2gpl)  
- UTF-8 + 名前生成の変更版: Emaki Sorano (aco2gpl-utf8)  

