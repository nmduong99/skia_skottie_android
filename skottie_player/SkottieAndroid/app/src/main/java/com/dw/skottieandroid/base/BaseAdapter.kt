package com.dw.skottieandroid.base

import androidx.recyclerview.widget.RecyclerView
abstract class BaseAdapter<T : RecyclerView.ViewHolder> : RecyclerView.Adapter<T>() {
    protected var mCurPosition = -1
    open fun notifySelectedItem(position: Int, payload: String? = null) {
        val oldPos: Int = mCurPosition
        mCurPosition = position
        if (oldPos != position) {
            if (payload != null) {
                notifyItemChanged(oldPos, payload)
            } else {
                notifyItemChanged(oldPos)
            }
        }
        if (position == -1) {
            return
        }
        if (payload != null) {
            notifyItemChanged(position, payload)
        } else {
            notifyItemChanged(position)
        }
    }

    open fun updateViewSelected(holder: T) {}
    open fun updatePremium(holder: T) {}

    override fun onBindViewHolder(holder: T, position: Int, payloads: MutableList<Any>) {
        if (payloads.isNotEmpty()) {
            payloads.forEach { payload ->
                when (payload) {
                    BA_UPDATE_VIEW_SELECTED -> updateViewSelected(holder)
                    BA_UPDATE_PREMIUM -> updatePremium(holder)
                }
            }
        } else {
            super.onBindViewHolder(holder, position, payloads)
        }
    }

    fun getSelectedPosition() = mCurPosition
}

const val BA_UPDATE_VIEW_SELECTED = "com.base.adapter.update.view.selected"
const val BA_UPDATE_PREMIUM = "com.base.adapter.update.premium"
const val NONE_SELECTED = -1