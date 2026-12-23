package com.example.myapplication.ui.kawaview

import androidx.compose.foundation.Image
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalSoftwareKeyboardController
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import com.example.myapplication.data.BmpDecoder
import com.example.myapplication.data.BmpEdit
import com.example.myapplication.data.BmpFrame
import com.example.myapplication.data.BmpMetadata

private enum class Tool(val title: String) {
    Transform("Obrót"), Resize("Rozmiar"), Crop("Kadruj"), Info("Dane")
}

@Composable
internal fun BmpEditor(
    frame: BmpFrame,
    busy: Boolean,
    onEdit: (BmpEdit) -> Unit,
    onDone: () -> Unit,
    modifier: Modifier = Modifier
) {
    var tool by rememberSaveable { mutableStateOf(Tool.Transform) }
    val keyboard = LocalSoftwareKeyboardController.current
    Column(
        modifier.fillMaxSize().imePadding().verticalScroll(rememberScrollState()).padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text("Edycja BMP", Modifier.weight(1f), style = MaterialTheme.typography.titleLarge)
            Button(enabled = !busy, onClick = onDone) { Text("Gotowe") }
        }
        Image(
            remember(frame) { frame.preview.asImageBitmap() },
            contentDescription = "Podgląd edytowanego obrazu",
            modifier = Modifier.fillMaxWidth().height(220.dp)
        )
        Text("${frame.width} × ${frame.height} px · ARGB8888", Modifier.align(Alignment.CenterHorizontally))
        if (busy) LinearProgressIndicator(Modifier.fillMaxWidth())
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceEvenly) {
            Tool.entries.forEach { option ->
                FilterChip(
                    selected = tool == option,
                    onClick = { keyboard?.hide(); tool = option },
                    label = { Text(option.title) },
                    enabled = !busy
                )
            }
        }
        when (tool) {
            Tool.Transform -> {
                Text("Obróć zgodnie z ruchem wskazówek zegara")
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    for (angle in listOf(90, 180, 270)) {
                        OutlinedButton(
                            onClick = { onEdit(BmpEdit.Rotate(angle)) },
                            enabled = !busy, modifier = Modifier.weight(1f)
                        ) { Text("$angle°") }
                    }
                }
                Text("Odbicie lustrzane")
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    for (vertical in listOf(false, true)) {
                        OutlinedButton(
                            onClick = { onEdit(BmpEdit.Flip(vertical)) },
                            enabled = !busy, modifier = Modifier.weight(1f)
                        ) { Text(if (vertical) "W pionie" else "W poziomie") }
                    }
                }
            }
            Tool.Info -> OriginalMetadata(frame.original)
            else -> key(frame, tool) {
                SizeControls(frame, tool == Tool.Crop, busy) {
                    keyboard?.hide()
                    onEdit(it)
                }
            }
        }
        Text("Zmiany dotyczą podglądu w aplikacji. Plik źródłowy pozostaje bez zmian.",
            style = MaterialTheme.typography.bodySmall)
    }
}

@Composable
private fun RowScope.NumberField(label: String, value: String, busy: Boolean, change: (String) -> Unit) {
    OutlinedTextField(
        value = value, onValueChange = { text ->
            if (text.length <= 8 && text.all { it in '0'..'9' }) change(text)
        },
        label = { Text(label) }, modifier = Modifier.weight(1f), enabled = !busy,
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number), singleLine = true
    )
}

@Composable
private fun SizeControls(frame: BmpFrame, crop: Boolean, busy: Boolean, onEdit: (BmpEdit) -> Unit) {
    var x by rememberSaveable { mutableStateOf("0") }
    var y by rememberSaveable { mutableStateOf("0") }
    var width by rememberSaveable { mutableStateOf(frame.width.toString()) }
    var height by rememberSaveable { mutableStateOf(frame.height.toString()) }
    var bilinear by rememberSaveable { mutableStateOf(true) }
    if (crop) {
        Text("Początek kadru w pikselach od lewego górnego rogu")
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            NumberField("X", x, busy) { x = it }
            NumberField("Y", y, busy) { y = it }
        }
    }
    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        NumberField("Szerokość", width, busy) { width = it }
        NumberField("Wysokość", height, busy) { height = it }
    }
    if (!crop) {
        Text("Interpolacja")
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            FilterChip(bilinear, { bilinear = true }, { Text("Dwuliniowa") }, enabled = !busy)
            FilterChip(!bilinear, { bilinear = false }, { Text("Najbliższy sąsiad") }, enabled = !busy)
        }
    }
    val left = x.toIntOrNull() ?: -1
    val top = y.toIntOrNull() ?: -1
    val w = width.toIntOrNull() ?: 0
    val h = height.toIntOrNull() ?: 0
    val error = when {
        w <= 0 || h <= 0 -> "Podaj dodatnie wymiary."
        crop && (left < 0 || top < 0 || left + w > frame.width || top + h > frame.height) ->
            "Kadr musi mieścić się w obrazie."
        w.toLong() * h > BmpDecoder.MAX_PIXELS -> "Maksymalnie 16 777 216 pikseli."
        else -> null
    }
    if (error != null) Text(error, color = MaterialTheme.colorScheme.error)
    Button(
        onClick = {
            onEdit(if (crop) BmpEdit.Crop(left, top, w, h) else BmpEdit.Resize(w, h, bilinear))
        },
        enabled = !busy && error == null, modifier = Modifier.fillMaxWidth()
    ) { Text(if (crop) "Przytnij" else "Zmień rozmiar") }
}

@Composable
private fun OriginalMetadata(m: BmpMetadata) {
    Text("Dane pliku źródłowego", style = MaterialTheme.typography.titleMedium)
    Text(listOf(
        "${m.width} × ${m.height} px · ${m.bits} bit/px · ${m.compression}",
        "Kolejność wierszy: " + if (m.topDown) "od góry" else "od dołu",
        "Rozmiar pliku: ${m.fileBytes} B",
        "Nagłówek DIB: ${m.dibBytes} B",
        "Początek pikseli: ${m.offset} B",
        "Dane pikseli: " + if (m.imageBytes == 0u) "nie podano" else "${m.imageBytes} B",
        "Rozdzielczość: ${m.xPpm} × ${m.yPpm} px/m",
        "Kolory palety: ${m.palette}",
        "Ważne kolory: " + if (m.importantColors == 0u) "wszystkie" else m.importantColors.toString()
    ).joinToString("\n"))
}
