/* aco2gpl-utf8-jp.c - PhotoshopパレットをGIMPパレットに変換するプログラム
 *
 * このソフトウェアはbaskervilleによるaco2gpl.cのフォーク（派生）です。
 * Copyright(C) 2006 Salvatore Sanfilippo <antirez at gmail dot com>
 * Copyright(C) 2010 Mindscratch
 * Copyright(C) 2011 baskerville
 * Copyright(C) 2024 Emaki Sorano
 * All Rights Reserved.
 *
 * このソフトウェアはGPLライセンス バージョン2の下で公開されます。
 * 詳細はソフトウェア配布物に含まれるLICENSEファイルを参照してください。
 *
 * --- 無保証条項 ---
 * このプログラムは無保証で提供されます。
 * このソフトウェアの使用によって生じたいかなる損害についても、
 * 開発者は一切の責任を負いません。
 *
 * --- 改訂履歴 ---
 *
 * このプログラムは、元の実装と比較して、メモリ管理、エラー処理、
 * および全体的な堅牢性を向上させるために修正・改良されました。
 *
 * 主な追加変更点：
 * - UTF-8対応（日本語のようなマルチバイト文字を含むカラー名も扱えます）
 * - 入力ファイル名に基づいたGPLパレット名の自動生成機能を追加
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h> // Windows APIを使用するために追加
#include <sys/stat.h> // access関数を使用するために追加 (Windows)
#else
#include <unistd.h> // access関数を使用するために追加 (Linux/macOS)
#endif

/* ACOカラーエントリーの構造体定義 */
struct acoentry {
    unsigned char r, g, b;
    char *name; /* UTF-8でエンコードされた名前。名前がない場合はNULL */
};

/* ACOファイル全体を表現する構造体 */
struct aco {
    int ver;    /* ACOファイルのバージョン: 1 または 2 */
    int len;    /* カラーの数 */
    struct acoentry *color; /* acoentry構造体の動的配列 */
};

/* 安全なメモリ割り当て関数。失敗するとエラーメッセージを出して終了 */
void *acomalloc(size_t len) {
    void *ptr = malloc(len);
    if (!ptr) {
        fprintf(stderr, "メモリ不足！\n");
        exit(1);
    }
    return ptr;
}

/* ファイルから16ビットのビッグエンディアンのワードを読み込む */
int readword(FILE *fp) {
    unsigned char buf[2];
    int retval = fread(buf, 1, 2, fp);
    // 2バイト読めなかったら、EOFまたはエラーと判断して-1を返す
    if (retval < 2) return -1;
    // ビッグエンディアンのバイトを結合して整数を返す
    return (buf[0] << 8) | buf[1];
}

/* ファイルからワードを読み込み、EOFの場合はエラーを出して終了する */
int mustreadword(FILE *fp) {
    int w = readword(fp);
    if (w == -1) {
        fprintf(stderr, "予期せぬファイルの終端です！\n");
        exit(1);
    }
    return w;
}

/* UTF-16BEからUTF-8への文字コード変換 */
int utf16_to_utf8(int c, char *out, int buflen) {
    // 出力バッファのサイズが0以下なら処理しない
    if (buflen <= 0) return 0;

    // 文字コードの範囲に応じてUTF-8に変換し、書き込まれたバイト数を返す
    if (c <= 0x7F) { // 1バイト文字 (ASCII)
        if (buflen < 1) return 0;
        out[0] = (char)c;
        return 1;
    } else if (c <= 0x7FF) { // 2バイト文字
        if (buflen < 2) return 0;
        out[0] = (char)(0xC0 | ((c >> 6) & 0x1F));
        out[1] = (char)(0x80 | (c & 0x3F));
        return 2;
    } else { // 3バイト文字
        if (buflen < 3) return 0;
        out[0] = (char)(0xE0 | ((c >> 12) & 0x0F));
        out[1] = (char)(0x80 | ((c >> 6) & 0x3F));
        out[2] = (char)(0x80 | (c & 0x3F));
        return 3;
    }
}

/* ACOファイルから1つのカラーエントリーを読み込み、変換する */
int convertcolor(FILE *fp, int ver, int *r, int *g, int *b, char *name, int buflen) {
    // 1. カラーの色空間を読み込む
    int cspace = mustreadword(fp);

    // 2. RGB以外の場合、次のエントリーへスキップする
    if (cspace != 0) {
        // カラー値4つを読み飛ばす
        for (int j = 0; j < 4; j++) mustreadword(fp);
        if (ver == 2) { // バージョン2の場合はさらに余分なデータを読み飛ばす
            mustreadword(fp);
            int namelen = mustreadword(fp);
            for (int j = 0; j < namelen; j++) mustreadword(fp);
        }
        fprintf(stderr, "RGBではないカラー（色空間 %d）はスキップされました\n", cspace);
        return 1; // スキップしたことを呼び出し元に伝える
    }

    // 3. RGBカラーの場合、R, G, B値を読み込む（0-65535の値が0-255に変換される）
    *r = mustreadword(fp)/256;
    *g = mustreadword(fp)/256;
    *b = mustreadword(fp)/256;
    mustreadword(fp); // Z値をスキップ

    // 4. バージョン1の場合は名前情報がないのでここで終了
    if (ver == 1) return 0;

    // 5. バージョン2の場合、カラー名を読み込んで変換する
    mustreadword(fp); // 不明なワードをスキップ
    int namelen = mustreadword(fp);
    int count = 0;

    for (int j = 0; j < namelen - 1; j++) {
        int c = mustreadword(fp); // UTF-16BE文字を1つ読み込む
        // ヌル文字やBOM（バイト順マーク）はスキップする
        if (c == 0 || c == 0xFEFF) continue;
        
        // UTF-16からUTF-8へ変換し、バッファに書き込む
        int written = utf16_to_utf8(c, name + count, buflen - count - 1);
        count += written;
        // バッファサイズを超える場合はループを終了（オーバーフロー防止）
        if (count >= buflen - 1) break;
    }
    name[count] = '\0'; // 文字列の終端にヌル文字を追加
    mustreadword(fp); // ヌルターミネーターをスキップ

    return 0; // 成功を返す
}

/* GIMPパレット形式（.gpl）の出力を生成する */
void gengpl(struct aco *aco, FILE *outfp, const char *palette_name) {
    // ヘッダー情報を出力
    fprintf(outfp, "GIMP Palette\nName: %s\nColumns: 16\n#", palette_name);

    // 各カラーエントリーをループしてRGB値と名前を出力
    for (int j = 0; j < aco->len; j++) {
        int r = aco->color[j].r;
        int g = aco->color[j].g;
        int b = aco->color[j].b;
        char *name = aco->color[j].name;
        // 名前がない場合は「Untitled」を使用
        if (!name || strlen(name) == 0) name = "Untitled";
        fprintf(outfp, "\n%d %d %d\t%s", r, g, b, name);
    }
    fprintf(outfp, "\n");
}

/* ACO構造体とそれに含まれるメモリを解放する */
void freeaco(struct aco *aco) {
    if (!aco) return;
    // カラー名のメモリを各要素ごとに解放
    for (int j = 0; j < aco->len; j++) {
        free(aco->color[j].name);
    }
    // カラー配列のメモリを解放
    free(aco->color);
    // ACO構造体自体のメモリを解放
    free(aco);
}

/* ACOファイルを読み込み、aco構造体を作成する */
struct aco *readaco(FILE *infp) {
    // 1. ファイルからバージョン番号を読み込む
    int ver = readword(infp);
    if (ver == -1) {
        fprintf(stderr, "エラー: ACOバージョンの読み込みに失敗しました。\n");
        return NULL;
    }

    fprintf(stderr, "ACOストリーム バージョン読み込み中: ");
    if (ver == 1) fprintf(stderr, "1 (Photoshop < 7.0)\n");
    else if (ver == 2) fprintf(stderr, "2 (Photoshop >= 7.0)\n");
    else {
        fprintf(stderr, "不明なACOバージョン %d\n", ver);
        return NULL; // 不明なバージョンはエラーとして扱う
    }

    // 2. カラー数を読み込む
    int colors = readword(infp);
    if (colors == -1) {
        fprintf(stderr, "エラー: カラー数の読み込みに失敗しました。\n");
        return NULL;
    }
    fprintf(stderr, "このファイルには %d 個のカラーが含まれています\n", colors);

    // 3. aco構造体とカラーエントリーの配列を動的に割り当てる
    struct aco *aco = acomalloc(sizeof(*aco));
    aco->len = colors;
    aco->color = acomalloc(sizeof(struct acoentry) * aco->len);
    aco->ver = ver;

    // 4. 各カラーエントリーをループで読み込み、構造体に格納する
    for (int j = 0; j < colors; j++) {
        int r, g, b;
        char name[512]; // カラー名を一時的に格納する固定長バッファ
        aco->color[j].name = NULL; // 初期化
        
        // convertcolor関数でカラー情報を読み込む。スキップされた場合はcontinue
        if (convertcolor(infp, ver, &r, &g, &b, name, sizeof(name))) continue;

        // 5. 読み込んだ情報をacoentry構造体にコピー
        aco->color[j].r = r;
        aco->color[j].g = g;
        aco->color[j].b = b;
        aco->color[j].name = strdup(name); // カラー名を動的に割り当ててコピー
    }
    return aco;
}

int main(int argc, char *argv[]) {
    // 1. 標準入出力（stdin, stdout）をデフォルトに設定
    FILE *infp = stdin;
    FILE *outfp = stdout;
    char palette_name[256] = "Converted ACO Palette";

#ifdef _WIN32
    // Windows環境での文字化け対策
    // コンソールの出力コードページをUTF-8に設定
    SetConsoleOutputCP(CP_UTF8);
    // Windows環境では、標準入出力をバイナリモードに設定
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    // 2. コマンドライン引数が3つの場合、ファイル指定として扱う
    if (argc == 3) {
        // 出力ファイル名と入力ファイル名が同一かチェック
        if (strcmp(argv[1], argv[2]) == 0) {
            fprintf(stderr, "エラー: 入力ファイルと出力ファイルは同じにできません。\n");
            return 1;
        }

        // 出力ファイルが既に存在するかチェック
        if (access(argv[2], F_OK) == 0) {
            fprintf(stderr, "エラー: ファイル '%s' は既に存在します。上書きを防ぐため、処理を中断します。\n", argv[2]);
            return 1;
        }

        // 入力ファイルを読み取りモードで開く
        infp = fopen(argv[1], "rb");
        if (!infp) {
            fprintf(stderr, "入力ファイルを開けません: %s (%s)\n", argv[1], strerror(errno));
            return 1;
        }
        // 出力ファイルを書き込みモードで開く
        outfp = fopen(argv[2], "wb");
        if (!outfp) {
            fprintf(stderr, "出力ファイルを開けません: %s (%s)\n", argv[2], strerror(errno));
            fclose(infp); // 失敗した場合、開いた入力ファイルを閉じる
            return 1;
        }

        // 3. パレット名を入力ファイル名から生成（拡張子を除去）
        const char *filename = strrchr(argv[1], '/');
        if (!filename) filename = strrchr(argv[1], '\\');
        filename = (filename) ? filename + 1 : argv[1];

        strncpy(palette_name, filename, sizeof(palette_name) - 1);
        palette_name[sizeof(palette_name) - 1] = '\0';

        char *dot = strrchr(palette_name, '.');
        if (dot) *dot = '\0'; // 拡張子を削除
    }

    // 4. ACOファイルを2回読み込もうと試みる（ACOファイルは2つのセクションで構成されるため）
    struct aco *aco1 = NULL, *aco2 = NULL;
    
    aco1 = readaco(infp); // 最初のセクションを読み込む
    if (aco1) {
        aco2 = readaco(infp); // 2番目のセクションを読み込む
    } else {
        // 最初のreadacoが失敗した場合、処理を継続しない
        goto cleanup;
    }

    fprintf(stderr, "GPL生成中...\n");

    // 5. 2番目のセクションがあればそれを使用し、なければ最初のセクションを使用する
    if (aco2) {
        gengpl(aco2, outfp, palette_name);
    } else if (aco1) {
        gengpl(aco1, outfp, palette_name);
    } else {
        fprintf(stderr, "データがありません！\n");
    }

// 6. 終了処理
cleanup:
    // ファイルを開いた場合、ファイルを閉じる
    if (argc == 3) {
        if (infp) fclose(infp);
        if (outfp) fclose(outfp);
    }

    // 動的に確保したメモリを解放する
    freeaco(aco1);
    freeaco(aco2);

    return 0;
}