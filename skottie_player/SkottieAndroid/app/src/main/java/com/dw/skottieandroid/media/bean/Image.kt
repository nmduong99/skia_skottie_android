package com.dw.skottieandroid.media.bean

open class Image : Media {
    constructor()
    constructor(
        id: Int,
        path: String,
        bucketName: String,
        folderName: String,
        createdTime: Long
    ) {
        this.id = id
        this.path = path
        this.bucketName = bucketName
        this.folderName = folderName
        this.createdTime = createdTime
    }
}