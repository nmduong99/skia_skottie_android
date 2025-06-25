package com.dw.skottieandroid.media.adaps

import android.view.LayoutInflater
import android.view.ViewGroup
import androidx.fragment.app.Fragment
import androidx.recyclerview.widget.RecyclerView
import com.bumptech.glide.request.RequestOptions
import com.dw.skottieandroid.base.BaseAdapter
import com.dw.skottieandroid.exts.load
import com.dw.skottieandroid.exts.visibility
import com.dw.skottieandroid.media.bean.AlbumMedia
import com.example.skottieandroid.R
import com.example.skottieandroid.databinding.AdapterAlbumBinding

class AlbumAdapter(
    private val fragment: Fragment,
    private val albumList: ArrayList<AlbumMedia>,
    private val listener: (ArrayList<AlbumMedia>, Int) -> Unit
) : BaseAdapter<AlbumAdapter.ViewHolder>() {
    init {
        mCurPosition = 0
    }

    inner class ViewHolder(val binding: AdapterAlbumBinding) :
        RecyclerView.ViewHolder(binding.root) {
        fun bind(fragment: Fragment, album: AlbumMedia) {
            binding.name.text = album.name
            binding.itemCount.text = album.itemCount.toString()
            binding.image.load(fragment, album.firstItemPath, RequestOptions().override(200, 200)
                .placeholder(R.drawable.ic_none_media)
                .error(R.drawable.ic_none_media)
            )
            updateViewSelected()
        }

        fun updateViewSelected() {
            binding.tick.visibility(mCurPosition == adapterPosition)
        }
    }

    override fun updateViewSelected(holder: ViewHolder) {
        holder.updateViewSelected()
    }

    override fun onBindViewHolder(holder: ViewHolder, position: Int) {
        holder.bind(fragment, albumList[position])
        holder.itemView.setOnClickListener {
            listener.invoke(albumList, holder.adapterPosition)
        }
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): ViewHolder {
        return ViewHolder(
            AdapterAlbumBinding.inflate(
                LayoutInflater.from(parent.context),
                parent,
                false
            )
        )
    }

    override fun getItemCount() = albumList.size
}