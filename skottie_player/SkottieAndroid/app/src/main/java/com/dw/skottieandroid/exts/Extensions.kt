package com.dw.skottieandroid.exts

import android.view.View
import android.widget.ImageView
import androidx.fragment.app.Fragment
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.lifecycleScope
import androidx.lifecycle.repeatOnLifecycle
import com.bumptech.glide.Glide
import com.bumptech.glide.request.RequestOptions
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.launch

fun Fragment.viewModelCollector(block: suspend CoroutineScope.() -> Unit) {
    lifecycleScope.launch {
        repeatOnLifecycle(Lifecycle.State.STARTED) {
            block.invoke(this)
        }
    }
}

fun ImageView.load(
    fragment: Fragment,
    data: Any,
    requestOptions: RequestOptions = RequestOptions()
) {
    Glide.with(fragment)
        .load(data)
        .apply(requestOptions)
        .into(this)
}

fun ImageView.loadAsset(
    fragment: Fragment,
    path: String,
    requestOptions: RequestOptions = RequestOptions()
) {
    load(fragment, "file:///android_asset/$path", requestOptions)
}

fun View.visibility(visible: Boolean, hideState: Int = View.GONE) {
    visibility = if (visible) View.VISIBLE else hideState
}

fun Boolean.isTrue(block: () -> Unit): Boolean {
    if (this) {
        block()
    }
    return this
}

fun Boolean.isFalse(block: () -> Unit): Boolean {
    if (!this) {
        block()
    }
    return this
}