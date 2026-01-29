package com.bstech.democompose.utils

import android.Manifest
import android.app.Activity
import android.content.Context
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.provider.MediaStore
import android.util.DisplayMetrics
import android.util.Size
import androidx.core.app.ActivityCompat
import androidx.core.content.ContextCompat

val DECODE_IMAGE_SIZE = Size(800, 800)
val BG_BLUR_DEFAULT = 10
val BG_BLUR_MAX = 20
enum class ScaleType {
    FIT,
    CROP,
}
enum class AspectRatio(val value: Float, val strVal: String) {
    R1_1(1f, "1:1"),
    R9_16(9f / 16f, "9:16"),
    R16_9(16f / 9f, "16:9"),
    R3_4(3f / 4f, "3:4"),
    R21_9(21f / 9f, "21:9"),
    R9_21(9f / 21f, "9:21"),
}
enum class QualityTier {
    P1080,   // Full HD
    P720,    // HD
    P480     // SD
}

fun calculateExportVideoSize(
    aspectRatio: AspectRatio,
    quality: QualityTier
): Size {
    return when (quality) {

        QualityTier.P1080 -> when (aspectRatio) {
            AspectRatio.R16_9 -> Size(1920, 1080)
            AspectRatio.R9_16 -> Size(1080, 1920)
            AspectRatio.R1_1  -> Size(1080, 1080)
//            AspectRatio.R4_5  -> Size(1080, 1350)
            AspectRatio.R21_9 -> Size(2560, 1080)
            AspectRatio.R9_21 -> Size(1080, 2560)
            AspectRatio.R3_4 -> Size(810, 1080)
//            AspectRatio.R9_21 -> Size(1080, 2560)
        }

        QualityTier.P720 -> when (aspectRatio) {
            AspectRatio.R16_9 -> Size(1280, 720)
            AspectRatio.R9_16 -> Size(720, 1280)
            AspectRatio.R1_1  -> Size(720, 720)
            AspectRatio.R21_9 -> Size(1706, 720)
            AspectRatio.R9_21 -> Size(720, 1706)
            AspectRatio.R3_4 -> Size(540, 720)
        }

        QualityTier.P480 -> when (aspectRatio) {
            AspectRatio.R16_9 -> Size(854, 480)
            AspectRatio.R9_16 -> Size(480, 854)
            AspectRatio.R1_1  -> Size(480, 480)
            AspectRatio.R21_9 -> Size(1138, 480)
            AspectRatio.R9_21 -> Size(480, 1138)
            AspectRatio.R3_4 -> Size(360, 480)
        }
    }
}
fun Uri.toPath(context: Context): String {
    val cursor = context.contentResolver.query(this, null, null, null, null)
    return if (cursor != null) {
        val columnIndex = cursor.getColumnIndex(MediaStore.Images.Media.DATA)
        cursor.moveToFirst()
        val filePath = cursor.getString(columnIndex)
        cursor.close()
        filePath
    } else ""
}

fun getPreviewSize(context: Context): Size {
    val displayMetrics: DisplayMetrics = context.resources.displayMetrics

    return when {
        displayMetrics.widthPixels <= 720 -> Size(720, 720)
        displayMetrics.widthPixels <= 1224 -> Size(800, 800)
        displayMetrics.widthPixels <= 1500 -> Size(1024, 1024)
        else -> DECODE_IMAGE_SIZE
    }
}
fun ensureLegacyWritePermission(
    activity: Activity,
    requestCode: Int = 1001
): Boolean {
    // Android 10+ không cần và không được xin quyền này
    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
        return true
    }

    val permission = Manifest.permission.WRITE_EXTERNAL_STORAGE

    return if (
        ContextCompat.checkSelfPermission(
            activity,
            permission
        ) == PackageManager.PERMISSION_GRANTED
    ) {
        true
    } else {
        ActivityCompat.requestPermissions(
            activity,
            arrayOf(permission),
            requestCode
        )
        false
    }
}
