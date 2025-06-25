package com.dw.skottieandroid.media.intefaces

import com.dw.skottieandroid.media.bean.Media

interface IMediaListener {
    fun onSelectMedia(mediaList: ArrayList<Media>, position: Int)
    fun onUnselectMedia(mediaList: ArrayList<Media>, position: Int)
}