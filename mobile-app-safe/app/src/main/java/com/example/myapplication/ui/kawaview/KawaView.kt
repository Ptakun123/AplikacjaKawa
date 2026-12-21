package com.example.myapplication.ui.kawaview

import android.graphics.Bitmap
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.example.myapplication.data.BmpDecoder
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.IOException

@Composable
fun AddKawaView(
    viewModel: KawaViewModel,
    onNavigateToWypicie: () -> Unit) {

    val kawaList by viewModel.kawaList.collectAsStateWithLifecycle()
    val snackBarHostState = remember { SnackbarHostState() }
    val contentResolver = LocalContext.current.contentResolver
    val scope = rememberCoroutineScope()
    var bmpPreview by remember { mutableStateOf<Bitmap?>(null) }
    var importingBmp by remember { mutableStateOf(false) }
    val bmpPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            scope.launch {
                importingBmp = true
                val bitmap = try {
                    withContext(Dispatchers.IO) {
                        contentResolver.openInputStream(uri)?.use { BmpDecoder.decode(it) }
                    }
                } catch (_: IOException) {
                    null
                } catch (_: SecurityException) {
                    null
                } finally {
                    importingBmp = false
                }
                if (bitmap == null) {
                    snackBarHostState.showSnackbar("Nie udało się wczytać pliku BMP.")
                } else {
                    bmpPreview = bitmap
                }
            }
        }
    }

    LaunchedEffect(Unit) { // 'Unit' sprawia, że nasłuch odpala się tylko raz przy starcie widoku
        viewModel.uiEvents.collect { event ->
            when (event) {
                is UiEventKawa.ShowSnackbar -> {
                    // Compose pokazuje Snackbar w bezpieczny sposób
                    snackBarHostState.showSnackbar(message = event.message)
                }
                is UiEventKawa.NavigateBack -> {
                    // Tu w przyszłości możesz wywołać nawigację po sukcesie
                }
            }
        }
    }

    // Główny kontener (odpowiednik pionowego LinearLayout)
    Scaffold(
        snackbarHost = {SnackbarHost(hostState = snackBarHostState)}
    ) { paddingValues ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(paddingValues)// match_parent w obu kierunkach
                .verticalScroll(rememberScrollState())
                .padding(24.dp),         // padding od krawędzi ekranu
            //verticalArrangement = Arrangement.Center, // Wyśrodkuj w pionie
            horizontalAlignment = Alignment.CenterHorizontally // Wyśrodkuj w poziomie
        ) {
            NazwaTextField(value = viewModel.nazwa, onValueChange = { text -> viewModel.nazwa = text })
            KrajTextField(value = viewModel.kraj, onValueChange = { text -> viewModel.kraj = text })
            PalenieTextField(value = viewModel.palenie, onValueChange = { text -> viewModel.palenie = text })
            GatunekTextField(value = viewModel.gatunek, onValueChange = { text -> viewModel.gatunek = text })
            OpisTextField(value = viewModel.opis, onValueChange = { text -> viewModel.opis = text })
            DodajKaweButton(onClick = {viewModel.zapiszKawe()})
            Button(
                onClick = {
                    bmpPicker.launch(arrayOf("image/bmp", "image/x-bmp", "image/x-ms-bmp"))
                },
                enabled = !importingBmp
            ) {
                Text(if (importingBmp) "Wczytywanie BMP…" else "Importuj BMP")
            }
            bmpPreview?.let { bitmap ->
                Image(
                    bitmap = remember(bitmap) { bitmap.asImageBitmap() },
                    contentDescription = "Podgląd pliku BMP",
                    modifier = Modifier.fillMaxWidth().heightIn(max = 240.dp)
                )
            }
            ListaKawText(kawaList)
            GoToWypicieButton({ onNavigateToWypicie() })
        }
    }
}

