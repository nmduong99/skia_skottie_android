package com.dw.skottieandroid.bean

import com.dw.skottieandroid.media.bean.Image
import com.dw.skottieandroid.media.bean.Media

data class StoryImage(
    var width: Int = 600,
    var height: Int = 600,
    var dr: Long = 1000L, // duration of 1 image
    var isFixed: Boolean = false, // fixed image, cannot select this image
) : Image() {
    /**
     * Don't change anything
     * must be `false`,
     * if change, pls check StorySelectMediaFragment.kt
     * @author datdt 28/09/2023
     */
    override fun equals(other: Any?): Boolean = false // [datdt 28/09/2023]

    /**
     * Don't change anything
     * for StoryImage.copy()
     * @author datdt 28/09/2023
     */
    fun copy() = StoryImage(width, height, dr, isFixed).apply {
        this.path = this@StoryImage.path
    }

    companion object {
        fun cloneStoryImageList(storyList: ArrayList<Media>): ArrayList<Media> =
            ArrayList(storyList.map { (it as StoryImage).copy() })
    }
}