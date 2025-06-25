package com.dw.skottieandroid.media.bean

class Music : Media {
    var name: String = ""
    var albumId: Long = -1L
    var duration: Long = -1L

    var rawId: Int = 0
    var isAssetMusic: Boolean = false
    var isOnlineMusic: Boolean = false
    var onlineFilename: String? = null
    var resKey: String? = null
    var thumbnail: String? = null
    var isVip: Boolean = false
    var tags: ArrayList<String>? = null

    constructor()
    constructor(
        id: Int,
        name: String,
        path: String,
        albumId: Long,
        duration: Long,
        createdTime: Long,
    ) {
        this.id = id
        this.name = name
        this.path = path
        this.albumId = albumId
        this.duration = duration
        this.createdTime = createdTime
    }

    constructor(name: String, path: String, duration: Long) {
        this.name = name
        this.path = path
        this.duration = duration
        this.isAssetMusic = true
    }

    constructor(name: String, path: String, duration: Long, isDefaultMusic: Boolean, rawId: Int) {
        this.name = name
        this.path = path
        this.duration = duration
        this.isAssetMusic = isDefaultMusic
        this.rawId = rawId
    }

    constructor(
        fileName: String,
        resKey: String,
        displayName: String?,
        thumbnail: String,
        vip: Boolean,
        duration: Long,
        tags: ArrayList<String>
    ) {
        this.onlineFilename = fileName
        this.resKey = resKey
        name = displayName!!
        this.duration = duration
        this.thumbnail = thumbnail
        this.isVip = vip
        isOnlineMusic = true
        this.tags = ArrayList(tags)
    }
}