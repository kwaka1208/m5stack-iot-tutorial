#pragma once
// ---------------------------------------------------------------
// settings.h: config.h と secrets.h をまとめて読み込む
//
// secrets.h がまだないときは、見本の secrets.example.h を代わりに読み込み、
// 画面で「secrets.h がありません」と知らせる。
// この本では書き換えません。
// ---------------------------------------------------------------
#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define SECRETS_READY 1
#else
#include "secrets.example.h"
#define SECRETS_READY 0
#endif
