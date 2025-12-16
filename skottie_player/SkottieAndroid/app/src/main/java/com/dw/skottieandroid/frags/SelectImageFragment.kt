package com.dw.skottieandroid.frags

import android.os.Bundle
import android.text.Html
import android.text.TextUtils
import android.widget.Toast
import androidx.fragment.app.activityViewModels
import androidx.recyclerview.widget.ItemTouchHelper
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import com.dw.skottieandroid.MainFragment
import com.dw.skottieandroid.MainFragment2
import com.dw.skottieandroid.bean.StoryImage
import com.dw.skottieandroid.exts.viewModelCollector
import com.dw.skottieandroid.exts.visibility
import com.dw.skottieandroid.media.adaps.MediaAdapter.Companion.PL_UPDATE_COUNT_SELECT
import com.dw.skottieandroid.media.adaps.SelectingMediaAdapter.Companion.PL_UPDATE_THUMB
import com.dw.skottieandroid.media.bean.Media
import com.dw.skottieandroid.media.bean.MediaAction
import com.dw.skottieandroid.media.draggable.SimpleItemTouchHelperCallback
import com.dw.skottieandroid.media.frags.MediaFragment
import com.dw.skottieandroid.vms.MainViewModel
import com.example.skottieandroid.R

class SelectImageFragment : MediaFragment() {
    init {
        arguments = Bundle().apply {
            putSerializable(KEY_TYPE, Media.MediaType.IMAGE)
            putSerializable(KEY_ACTION, MediaAction.ADD)
        }
    }

    private val viewModel: MainViewModel by activityViewModels()
    override fun initView() {
        super.initView()
        viewModelCollector {
            viewModel.selectingMediaList.collect { newList ->
                selectingMediaList.forEachIndexed { index, media ->
                    if (media.path.equals(newList[index].path, true).not()) {
                        media.path = newList[index].path
                        selectingMediaAdapter.notifyItemChanged(index, PL_UPDATE_THUMB)
                        binding.recyclerViewSelecting.scrollToPosition(index)
                    }
                }

                newList.filterIsInstance(StoryImage::class.java)
                    .filter { !it.isFixed && it.path.isNotEmpty() }
                    .also {
                        binding.textSelectedPhotos.text = Html.fromHtml(
                            getString(R.string.select_0_photos).replace(
                                "0", "<font color='#9EF532'>${it.size}</font>"
                            ), Html.FROM_HTML_OPTION_USE_CSS_COLORS
                        )
//                    binding.buttonNext.text = getString(R.string.next_0).replace("0", "${it.size}")
                    }
            }
        }

        selectingMediaList.apply {
            clear()
            addAll(StoryImage.cloneStoryImageList(viewModel.selectingMediaList.value))
        }

        binding.recyclerViewSelecting.apply {
            layoutManager = LinearLayoutManager(context, RecyclerView.HORIZONTAL, false)
            adapter = selectingMediaAdapter
        }
        ItemTouchHelper(
            SimpleItemTouchHelperCallback(
                selectingMediaAdapter, SimpleItemTouchHelperCallback.HORIZONTAL
            )
        ).attachToRecyclerView(binding.recyclerViewSelecting)

        binding.buttonClearAll.setOnClickListener {
            clearAllSelectingMedia()
        }
        binding.buttonClearAll2.setOnClickListener {
            clearAllSelectingMedia()
        }

        binding.buttonNext.setOnClickListener {
            onClickButtonNext()
        }
        binding.buttonNext2.setOnClickListener {
            onClickButtonNext()
        }

        binding.layoutSelected.visibility(true)
    }

    override fun onBackPressed() {
        activity?.finish()
    }

    override fun onSelectMedia(mediaList: ArrayList<Media>, position: Int) {
        viewModel.updateSelectingStoryImage(mediaList[position]).also { hasEmpty ->
            mediaAdapter.notifyItemChanged(position, PL_UPDATE_COUNT_SELECT)
            if (!hasEmpty) {
                Toast.makeText(
                    context,
                    R.string.all_empty_slots_have_been_selected,
                    Toast.LENGTH_SHORT
                ).show()
            }
        }
    }

    override fun onUnselectMedia(mediaList: ArrayList<Media>, position: Int) {
        filteredMediaList.indexOfFirst { it.path.equals(mediaList[position].path, true) }.let {
            if (it != -1) {
                mediaAdapter.notifyItemChanged(it, PL_UPDATE_COUNT_SELECT)
            }
        }
        viewModel.removeSelectingStoryImage(position)
    }

    fun getNumberSelectedImage(path: String): Int {
        return viewModel.getNumberSelectedImage(path)
    }

    override fun updateCountChangeAlbum(albumName: String) {
        val selectingList = viewModel.selectingMediaList.value.filter { it.path.isNotEmpty() }
        binding.mediaAlbum.text = albumName
        filteredMediaList.filter { m ->
            selectingList.map { s -> s.path }.toHashSet().contains(m.path)
        }.forEach { media ->
            mediaAdapter.notifyItemChanged(
                filteredMediaList.indexOf(media), PL_UPDATE_COUNT_SELECT
            )
        }
    }

    private fun clearAllSelectingMedia() {
        val clone = StoryImage.cloneStoryImageList(selectingMediaList)
        viewModel.createNewSelectingStoryImage()
        binding.recyclerViewSelecting.scrollToPosition(0)
        clone.map { it.path }.toHashSet().forEach { path ->
            if (TextUtils.isEmpty(path).not()) {
                filteredMediaList.map { it.path }.indexOf(path).also { index ->
                    if (index != -1) {
                        mediaAdapter.notifyItemChanged(index, PL_UPDATE_COUNT_SELECT)
                    }
                }
            }
        }
    }

    private fun onClickButtonNext() {
        viewModel.getNumberSlotEmpty().also { numberSlotEmpty ->
            if (numberSlotEmpty == 0) {
                baseActivity?.addFragment(
                    fragment = MainFragment2(),
                    idContainer = R.id.main_container
                )
            } else {
                Toast.makeText(
                    context,
                    getString(R.string.you_need_to_choose_more_0_photos).replace(
                        "0",
                        "$numberSlotEmpty"
                    ),
                    Toast.LENGTH_SHORT
                ).show()
            }
        }
    }
}