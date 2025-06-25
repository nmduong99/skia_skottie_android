package com.dw.skottieandroid.media.adaps

import android.annotation.SuppressLint
import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.recyclerview.widget.RecyclerView
import com.bumptech.glide.request.RequestOptions
import com.dw.skottieandroid.base.BaseAdapter
import com.dw.skottieandroid.exts.load
import com.dw.skottieandroid.media.bean.Media
import com.dw.skottieandroid.media.draggable.ItemTouchHelperAdapter
import com.dw.skottieandroid.media.draggable.ItemTouchHelperViewHolder
import com.dw.skottieandroid.media.draggable.OnStartDragListener
import com.dw.skottieandroid.media.frags.MediaFragment
import com.dw.skottieandroid.media.intefaces.IMediaListener
import com.example.skottieandroid.R
import com.example.skottieandroid.databinding.AdapterSelectingMediaBinding
import java.util.Collections
import kotlin.math.abs
import kotlin.math.min

class SelectingMediaAdapter(
    val fragment: MediaFragment,
    val mediaList: ArrayList<Media>,
    val listener: IMediaListener,
    val dragListener: OnStartDragListener? = null
) : BaseAdapter<SelectingMediaAdapter.ViewHolder>(), ItemTouchHelperAdapter {
    companion object {
        const val PL_UPDATE_THUMB = "PL_UPDATE_THUMB"
        const val PL_UPDATE_INDEX = "PL_UPDATE_INDEX"
    }

    inner class ViewHolder(val binding: AdapterSelectingMediaBinding) :
        RecyclerView.ViewHolder(binding.root), ItemTouchHelperViewHolder {
        fun bind(fragment: MediaFragment, media: Media) {
            updateThumb(media)
            binding.viewSelected.isSelected = false

            updateIndex()
        }

        @SuppressLint("SetTextI18n")
        fun updateIndex() {
            binding.number.text = "${adapterPosition + 1}"
        }

        fun updateThumb(media: Media) {
            binding.mediaThumb.load(
                fragment, media.path, RequestOptions()
                    .placeholder(R.drawable.ic_none_media)
                    .error(R.drawable.ic_none_media)
                    .override(300, 300)
            )
        }

        override fun onItemSelected() {
            binding.viewSelected.isSelected = true
        }

        override fun onItemClear() {
            binding.viewSelected.isSelected = false
        }
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int, payloads: MutableList<Any>) {
        if (payloads.isNotEmpty()) {
            payloads.forEach { payload ->
                when (payload) {
                    PL_UPDATE_THUMB -> holder.updateThumb(mediaList[position])
                    PL_UPDATE_INDEX -> holder.updateIndex()
                }
            }
            return
        }
        super.onBindViewHolder(holder, position, payloads)
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int) {
        holder.bind(fragment, mediaList[position])
                holder.binding.buttonClear.setOnClickListener {
            listener.onUnselectMedia(mediaList, holder.adapterPosition)
        }
    }

    override fun onItemMove(fromPosition: Int, toPosition: Int): Boolean {
        val fromItem = mediaList[fromPosition]
        Collections.swap(mediaList, fromPosition, toPosition)
        notifyItemMoved(fromPosition, toPosition)
        notifyItemRangeChanged(
            min(fromPosition, toPosition),
            abs(fromPosition - toPosition) + 1,
            PL_UPDATE_INDEX
        )
        dragListener?.onDragComplete(fromPosition, toPosition)
        return true
    }

    override fun onItemDismiss(viewHolder: RecyclerView.ViewHolder, position: Int) {

    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): ViewHolder {
        return ViewHolder(
            AdapterSelectingMediaBinding.inflate(
                LayoutInflater.from(parent.context),
                parent,
                false
            )
        )
    }

    override fun getItemCount() = mediaList.size
}