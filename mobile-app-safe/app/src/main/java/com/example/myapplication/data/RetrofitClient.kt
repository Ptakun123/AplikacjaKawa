package com.example.myapplication.data

import com.jakewharton.retrofit2.converter.kotlinx.serialization.asConverterFactory
import kotlinx.serialization.json.Json
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.logging.HttpLoggingInterceptor
import retrofit2.Retrofit

object RetrofitClient {
    // Physical devices need adb reverse tcp:5000 tcp:5000 after connecting over USB.
    private val baseUrl = if (android.os.Build.HARDWARE in setOf("goldfish", "ranchu")) {
        "http://10.0.2.2:5000/"
    } else {
        "http://127.0.0.1:5000/"
    }
    private val json = Json {
        ignoreUnknownKeys = true
        coerceInputValues = true
    }
    private val logging = HttpLoggingInterceptor().apply { //logowanie w logcat
        level = HttpLoggingInterceptor.Level.BODY
    }
    private val okHttpClient = OkHttpClient.Builder()
        .addInterceptor(logging)
        .build()

    private val retrofit: Retrofit by lazy {
        Retrofit.Builder()
            .baseUrl(baseUrl)
            .client(okHttpClient)
            .addConverterFactory(json.asConverterFactory("application/json".toMediaType()))
            .build()
    }

    // Gotowy serwis do użycia w Repozytorium
    val authService: AuthService by lazy {
        retrofit.create(AuthService::class.java)
    }
}
