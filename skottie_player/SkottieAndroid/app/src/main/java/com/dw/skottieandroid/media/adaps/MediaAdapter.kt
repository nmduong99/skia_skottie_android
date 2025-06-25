package com.dw.skottieandroid.media.adaps

import android.annotation.SuppressLint
import android.view.LayoutInflater
import android.view.ViewGroup
import android.widget.Toast
import androidx.recyclerview.widget.RecyclerView
import com.dw.skottieandroid.base.BaseAdapter
import com.dw.skottieandroid.exts.load
import com.dw.skottieandroid.exts.visibility
import com.dw.skottieandroid.media.bean.Media
import com.dw.skottieandroid.media.frags.MediaFragment
import com.dw.skottieandroid.media.intefaces.IMediaListener
import com.example.skottieandroid.R
import com.example.skottieandroid.databinding.AdapterMediaBinding

class MediaAdapter(
    private val fragment: MediaFragment,
    private val mediaList: ArrayList<Media>,
    private val listener: IMediaListener
) : BaseAdapter<MediaAdapter.ViewHolder>() {
    companion object {
        const val PL_UPDATE_COUNT_SELECT = "PL_UPDATE_COUNT_SELECT"
    }

    inner class ViewHolder(internal val binding: AdapterMediaBinding) :
        RecyclerView.ViewHolder(binding.root) {
        fun bind(fragment: MediaFragment, media: Media) {
            binding.mediaThumb.load(fragment, media.path)
            binding.mediaTime.visibility(media.isVideo())
            updateCountSelect(media)
        }

        @SuppressLint("SetTextI18n")
        fun updateCountSelect(media: Media) {
            if (media.isVideo()) {
                binding.textNumberSelected.visibility(false)
                binding.viewSelected.visibility(false)
            } else {
                binding.textNumberSelected.visibility(false)
                binding.viewSelected.visibility(false)
            }
        }
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int, payloads: MutableList<Any>) {
        if (payloads.isNotEmpty()) {
            payloads.forEach { payload ->
                when (payload) {
                    PL_UPDATE_COUNT_SELECT -> holder.updateCountSelect(mediaList[position])
                }
            }
            return
        }
        super.onBindViewHolder(holder, position, payloads)
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int) {
        mediaList.getOrNull(position)?.let {
            holder.bind(fragment, it)
        }
        holder.itemView.setOnClickListener {
            if (mediaList[holder.adapterPosition].isError) {
                Toast.makeText(fragment.context, R.string.image_is_error, Toast.LENGTH_SHORT).show()
            } else {
                listener.onSelectMedia(mediaList, holder.adapterPosition)
            }
        }
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): ViewHolder {
        return ViewHolder(
            AdapterMediaBinding.inflate(
                LayoutInflater.from(parent.context),
                parent,
                false
            )
        )
    }

    override fun getItemCount() = mediaList.size
}