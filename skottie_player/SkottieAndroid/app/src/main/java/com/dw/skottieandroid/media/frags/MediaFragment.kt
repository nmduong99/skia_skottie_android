package com.dw.skottieandroid.media.frags

import android.annotation.SuppressLint
import android.os.Build
import android.os.Bundle
import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.Toast
import androidx.recyclerview.widget.GridLayoutManager
import androidx.recyclerview.widget.LinearLayoutManager
import androidx.recyclerview.widget.RecyclerView
import com.dw.skottieandroid.base.BA_UPDATE_VIEW_SELECTED
import com.dw.skottieandroid.base.BaseFragment
import com.dw.skottieandroid.media.adaps.AlbumAdapter
import com.dw.skottieandroid.media.adaps.MediaAdapter
import com.dw.skottieandroid.media.adaps.SelectingMediaAdapter
import com.dw.skottieandroid.media.bean.AlbumMedia
import com.dw.skottieandroid.media.bean.Media
import com.dw.skottieandroid.media.bean.MediaAction
import com.dw.skottieandroid.media.datas.MediaLoader
import com.dw.skottieandroid.media.draggable.OnStartDragListener
import com.dw.skottieandroid.media.intefaces.IMediaListener
import com.example.skottieandroid.R
import com.example.skottieandroid.databinding.FragmentMediaBinding
import java.io.File
import java.util.concurrent.Executors

open class MediaFragment : BaseFragment<FragmentMediaBinding>(), IMediaListener,
    OnStartDragListener {

    companion object {
        const val TAG = "MediaFragment"
        const val KEY_TYPE = "KEY_TYPE"
        const val KEY_ACTION = "KEY_ACTION"
        fun newInstance(
            mediaType: Media.MediaType = Media.MediaType.NONE,
            mediaAction: MediaAction = MediaAction.ADD
        ) = MediaFragment().apply {
            arguments = Bundle().apply {
                putSerializable(KEY_TYPE, mediaType)
                putSerializable(KEY_ACTION, mediaAction)
            }
        }
    }

    private val mediaType by lazy {
        (if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            arguments?.getSerializable(KEY_TYPE, Media.MediaType::class.java)
        } else {
            arguments?.getSerializable(KEY_TYPE) as? Media.MediaType
        }) ?: Media.MediaType.NONE
    }
    private val mediaAction by lazy {
        (if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            arguments?.getSerializable(KEY_ACTION, MediaAction::class.java)
        } else {
            arguments?.getSerializable(KEY_ACTION) as? MediaAction
        }) ?: MediaAction.ADD
    }

    protected val mediaList = ArrayList<Media>()
    protected val selectingMediaList = ArrayList<Media>()
    protected val filteredMediaList = ArrayList<Media>()
    protected val albumList = ArrayList<AlbumMedia>()
    protected open val mediaAdapter by lazy {
        MediaAdapter(this@MediaFragment, filteredMediaList, this)
    }
    protected val albumAdapter by lazy {
        AlbumAdapter(this@MediaFragment, albumList, ::onSelectAlbum)
    }
    protected val selectingMediaAdapter by lazy {
        SelectingMediaAdapter(this@MediaFragment, selectingMediaList, this, dragListener = this)
    }

    private val executorService = Executors.newCachedThreadPool()

    override fun initBinding(
        inflater: LayoutInflater,
        container: ViewGroup?
    ): FragmentMediaBinding {
        return FragmentMediaBinding.inflate(inflater, container, false)
    }

    override fun onDestroyView() {
        executorService.shutdown()
        super.onDestroyView()
    }

    @SuppressLint("NotifyDataSetChanged")
    override fun initView() {
        binding.recyclerView.apply {
            layoutManager = GridLayoutManager(context, 3)
            adapter = mediaAdapter
        }

        binding.recyclerViewAlbum.apply {
            layoutManager = LinearLayoutManager(context)
            adapter = albumAdapter
        }

        binding.mediaAlbum.setOnClickListener {
            if (albumList.size > 0) {
                toggleShowHideAlbum()
            } else {
                Toast.makeText(context, R.string.no_media, Toast.LENGTH_SHORT).show()
            }
        }

        binding.buttonBack.setOnClickListener {
            onBackPressed()
        }

        loadData()
    }

    @SuppressLint("NotifyDataSetChanged")
    private fun loadData() {
        binding.root.postDelayed({
            binding.progressBar.visibility = View.VISIBLE
            executorService.execute {
                context?.let { context ->
                    val data = when (mediaType) {
                        Media.MediaType.IMAGE -> MediaLoader.getAllImage(context)
                        Media.MediaType.VIDEO -> MediaLoader.getAllVideo(context)
                        else -> ArrayList<Media>()
                    }
                    if (isAdded) {
                        mediaList.clear()
                        mediaList.addAll(data)
                        filteredMediaList.clear()
                        filteredMediaList.addAll(mediaList)

                        albumList.clear()
                        mediaList.firstOrNull()?.let {
                            albumList.add(
                                AlbumMedia(
                                    name = getString(R.string.all),
                                    bucket = getString(R.string.all),
                                    itemCount = mediaList.size,
                                    firstItemPath = it.path
                                )
                            )
                        }
                        mediaList.map { it.bucketName }
                            .toSet().sortedBy { it.first().lowercase() }
                            .forEachIndexed { index, bucketName ->
                                albumList.add(
                                    AlbumMedia(
                                        name = File(bucketName).name,
                                        bucket = bucketName,
                                        itemCount = mediaList.count {
                                            it.bucketName.equals(
                                                bucketName,
                                                true
                                            )
                                        },
                                        firstItemPath = mediaList.firstOrNull {
                                            it.bucketName.equals(
                                                bucketName,
                                                true
                                            )
                                        }?.path ?: ""
                                    )
                                )
                            }

                        handler.post {
                            binding.progressBar.visibility = View.GONE
                            if (mediaList.isEmpty()) {
                                binding.textNoMedia.visibility = View.VISIBLE
                            } else {
                                mediaAdapter.notifyDataSetChanged()
                                albumAdapter.notifyDataSetChanged()
                            }
                        }
                    }
                }
            }
        }, 250)
    }

    private fun isShowingMediaAlbum() = binding.mediaAlbum.isSelected
    private fun toggleShowHideAlbum() {
        if (isShowingMediaAlbum()) {
                binding.recyclerViewAlbum.visibility = View.GONE
        } else {
            binding.recyclerViewAlbum.visibility = View.VISIBLE
            binding.recyclerViewAlbum.scrollToPosition(0)
        }
        binding.mediaAlbum.isSelected = !isShowingMediaAlbum()
    }

    open fun updateCountChangeAlbum(albumName: String) {

    }

    override fun onSelectMedia(mediaList: ArrayList<Media>, position: Int) {
    }

    override fun onUnselectMedia(mediaList: ArrayList<Media>, position: Int) {
    }

    @SuppressLint("NotifyDataSetChanged")
    private fun onSelectAlbum(albumList: ArrayList<AlbumMedia>, position: Int) {
        albumList.getOrNull(position)?.let { album ->
            albumAdapter.notifySelectedItem(position, BA_UPDATE_VIEW_SELECTED)
            filteredMediaList.clear()
            mediaList.filter { it.bucketName.equals(album.bucket, true) }.also {
                filteredMediaList.addAll(it.ifEmpty { mediaList })
            }
            mediaAdapter.notifyDataSetChanged()
            toggleShowHideAlbum()
            updateCountChangeAlbum(album.name)
        }
    }

    override fun onStartDrag(viewHolder: RecyclerView.ViewHolder?) {

    }

    override fun onDragComplete(fromPosition: Int, toPosition: Int) {
//        viewModel.reorderSelectingStoryImage(fromPosition, toPosition)
    }
}

