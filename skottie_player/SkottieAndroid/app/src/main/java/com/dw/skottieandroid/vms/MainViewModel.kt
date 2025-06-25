package com.dw.skottieandroid.vms

import android.text.TextUtils
import androidx.lifecycle.ViewModel
import com.dw.skottieandroid.bean.StoryImage
import com.dw.skottieandroid.media.bean.Media
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update

class MainViewModel : ViewModel() {

    // list selecting media using in making video, then add all to _inputStoryList
    private val _selectingMediaList = MutableStateFlow(ArrayList<Media>())
    val selectingMediaList = _selectingMediaList.asStateFlow()
    //
    fun createNewSelectingStoryImage(
        mediaList: ArrayList<Media>? = null,
    ) {
        _selectingMediaList.update { sml ->
            val clone = StoryImage.cloneStoryImageList(mediaList ?: sml).filterNot {
                (it as StoryImage).isFixed
            }
            clone.forEach {
                it.path = ""
            }
            clone as ArrayList<Media>
        }
    }

    fun updateSelectingStoryImage(media: Media): Boolean {
        selectingMediaList.value.indexOfFirst { TextUtils.isEmpty(it.path) }.let {
            if (it == -1) return false
            _selectingMediaList.update { mediaList ->
                val clone = StoryImage.cloneStoryImageList(mediaList)
                clone[it].path = media.path
                clone
            }
            return true
        }
    }

    fun removeSelectingStoryImage(position: Int) {
        _selectingMediaList.update { mediaList ->
            val clone = StoryImage.cloneStoryImageList(mediaList)
            clone[position].path = ""
            clone
        }
    }

    fun reorderSelectingStoryImage(fromPosition: Int, toPosition: Int) {
        _selectingMediaList.update { mediaList ->
            val tempPath = mediaList[fromPosition].path
            mediaList[fromPosition].path = mediaList[toPosition].path
            mediaList[toPosition].path = tempPath
            mediaList
        }
    }

    fun getNumberSlotEmpty(): Int {
        return selectingMediaList.value.filter { TextUtils.isEmpty(it.path) }.size
    }

    fun getNumberSelectedImage(path: String): Int {
        return selectingMediaList.value.count { path.equals(it.path, true) }
    }
}