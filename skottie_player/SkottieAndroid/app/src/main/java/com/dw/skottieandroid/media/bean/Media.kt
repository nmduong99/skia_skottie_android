package com.dw.skottieandroid.media.bean

import android.provider.MediaStore

abstract class Media {
    var id: Int = -1
    var path: String = ""
    var bucketName: String = ""
    var createdTime: Long = System.currentTimeMillis()
    var itemCount: Long = 1L
    var folderName: String = ""
    var isError: Boolean = false

    enum class MediaType {
        NONE,
        AUDIO,
        VIDEO,
        IMAGE,
    }

    fun isVideo(): Boolean {
        return this is Video
    }

    fun isImage(): Boolean {
        return this is Image
    }
}