package com.dw.skottieandroid.media.bean

class Video : Media {
    var duration: Long = -1L

    constructor()
    constructor(
        id: Int,
        path: String,
        duration: Long,
        bucketName: String,
        folderName: String,
        createdTime: Long
    ) {
        this.id = id
        this.path = path
        this.duration = duration
        this.bucketName = bucketName
        this.folderName = folderName
        this.createdTime = createdTime
    }
}