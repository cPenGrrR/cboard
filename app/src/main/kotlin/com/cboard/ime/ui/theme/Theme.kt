// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Cboard contributors
//
// Cboard：Android 简体中文拼音输入法（全离线，librime + rime-ice）。
// 授权全文见仓库根目录 LICENSE。
//
// 主题：Material 3 Expressive + Material You 动态取色。

package com.cboard.ime.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.MaterialExpressiveTheme
import androidx.compose.material3.MotionScheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.dynamicDarkColorScheme
import androidx.compose.material3.dynamicLightColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.platform.LocalContext

// 动态取色不可用时的回退配色（minSdk 33，动态取色始终可用，保留作兜底）。
private val DarkColorScheme = darkColorScheme(
  primary = primaryDark,
  primaryContainer = primaryContainerDark,
  secondary = secondaryDark,
  tertiary = tertiaryDark
)

private val LightColorScheme = lightColorScheme(
  primary = primaryLight,
  primaryContainer = primaryContainerLight,
  secondary = secondaryLight,
  tertiary = tertiaryLight
)

@OptIn(ExperimentalMaterial3ExpressiveApi::class)
@Composable
fun CboardTheme(
  darkTheme: Boolean = isSystemInDarkTheme(),
  // Material You：默认跟随系统壁纸取色
  dynamicColor: Boolean = true,
  content: @Composable () -> Unit
) {
  val colorScheme = when {
    dynamicColor -> {
      val context = LocalContext.current
      if (darkTheme) dynamicDarkColorScheme(context) else dynamicLightColorScheme(context)
    }
    darkTheme -> DarkColorScheme
    else -> LightColorScheme
  }

  MaterialExpressiveTheme(
    colorScheme = colorScheme,
    motionScheme = MotionScheme.expressive(),
    typography = Typography,
    content = content
  )
}
