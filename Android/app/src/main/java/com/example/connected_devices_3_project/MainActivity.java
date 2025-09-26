package com.example.connected_devices_3_project;

import android.graphics.PorterDuff;
import android.graphics.drawable.LayerDrawable;
import android.os.Bundle;
import android.widget.ProgressBar;
import android.widget.SeekBar;
import android.widget.TextView;

import androidx.activity.EdgeToEdge;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.graphics.Insets;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowInsetsCompat;

import org.w3c.dom.Text;

public class MainActivity extends AppCompatActivity {

    private ProgressBar progressBar1, progressBar2;
    private SeekBar seekBar;
    private TextView coffeeValueLabel;
    private TextView sugarValueLabel;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        EdgeToEdge.enable(this);
        setContentView(R.layout.activity_main);

        progressBar1 = findViewById(R.id.progressBar1);
        progressBar2 = findViewById(R.id.progressBar2);
        seekBar = findViewById(R.id.seekBar);

        coffeeValueLabel = findViewById(R.id.coffee_value_label);
        sugarValueLabel = findViewById(R.id.sugar_value_label);

        seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
                // Update both progress bars when seekbar changes
                progressBar1.setProgress(progress);
                progressBar2.setProgress(progress);

                coffeeValueLabel.setText(String.valueOf(progress) + "%");
                sugarValueLabel.setText(String.valueOf(progress) + "%");

                updateProgressBarColor(progressBar1, progress);
                updateProgressBarColor(progressBar2, progress);
            }

            @Override
            public void onStartTrackingTouch(SeekBar seekBar) {
                // Optional: Handle actions when user starts interacting with seekbar
            }

            @Override
            public void onStopTrackingTouch(SeekBar seekBar) {
                // Optional: Handle actions when user stops interacting with seekbar
            }
        });
    }

    // Method to change progress bar color based on progress value
    private void updateProgressBarColor(ProgressBar progressBar, int progress) {
        int color;

        if (progress >= 75) {
            color = getResources().getColor(android.R.color.holo_green_light); // Green
        } else if (progress >= 50) {
            color = getResources().getColor(android.R.color.holo_orange_light); // Yellow/Orange
        } else if (progress >= 25) {
            color = getResources().getColor(android.R.color.holo_orange_dark); // Orange
        } else {
            color = getResources().getColor(android.R.color.holo_red_light); // Red
        }

        // Get the drawable and set the color filter on the progress layer
        LayerDrawable drawable = (LayerDrawable) progressBar.getProgressDrawable();
        drawable.findDrawableByLayerId(android.R.id.progress).setColorFilter(color, PorterDuff.Mode.SRC_IN);
    }
}