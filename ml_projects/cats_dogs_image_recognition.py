import argparse
from pathlib import Path

import numpy as np
import tensorflow as tf
from sklearn.model_selection import train_test_split


SEED = 42


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Train cats vs dogs classifier with EfficientNetB0."
    )
    parser.add_argument("--data_dir", type=str, default="train", help="Path to train folder")
    parser.add_argument("--img_size", type=int, default=224, help="Image size")
    parser.add_argument("--batch_size", type=int, default=32, help="Batch size")
    parser.add_argument("--head_epochs", type=int, default=6, help="Epochs for frozen base")
    parser.add_argument("--finetune_epochs", type=int, default=10, help="Epochs for fine-tune")
    parser.add_argument(
        "--model_path",
        type=str,
        default="best_cats_dogs_efficientnet.keras",
        help="Where to save best model",
    )
    return parser.parse_args()


def collect_paths_and_labels(data_dir: Path):
    all_files = sorted(data_dir.glob("*.*"))
    image_paths = []
    labels = []

    for p in all_files:
        name = p.name.lower()
        if "cat" in name:
            image_paths.append(str(p))
            labels.append(0)
        elif "dog" in name:
            image_paths.append(str(p))
            labels.append(1)

    if not image_paths:
        raise ValueError(
            "No images found. Put cat/dog files into train folder "
            "(example: cat.0.jpg, dog.0.jpg)."
        )

    return np.array(image_paths), np.array(labels, dtype=np.int32)


def split_data(paths: np.ndarray, labels: np.ndarray):
    x_train, x_temp, y_train, y_temp = train_test_split(
        paths, labels, test_size=0.3, stratify=labels, random_state=SEED
    )
    x_val, x_test, y_val, y_test = train_test_split(
        x_temp, y_temp, test_size=0.5, stratify=y_temp, random_state=SEED
    )
    return (x_train, y_train), (x_val, y_val), (x_test, y_test)


def decode_and_resize(image_path: tf.Tensor, label: tf.Tensor, img_size: int):
    image = tf.io.read_file(image_path)
    image = tf.image.decode_jpeg(image, channels=3)
    image = tf.image.resize(image, [img_size, img_size])
    return image, tf.cast(label, tf.float32)


def make_dataset(paths, labels, img_size: int, batch_size: int, training: bool):
    ds = tf.data.Dataset.from_tensor_slices((paths, labels))
    if training:
        ds = ds.shuffle(min(len(paths), 10000), seed=SEED, reshuffle_each_iteration=True)
    ds = ds.map(
        lambda p, y: decode_and_resize(p, y, img_size),
        num_parallel_calls=tf.data.AUTOTUNE,
    )
    ds = ds.batch(batch_size).prefetch(tf.data.AUTOTUNE)
    return ds


def build_model(img_size: int):
    inputs = tf.keras.Input(shape=(img_size, img_size, 3))
    aug = tf.keras.Sequential(
        [
            tf.keras.layers.RandomFlip("horizontal"),
            tf.keras.layers.RandomRotation(0.08),
            tf.keras.layers.RandomZoom(0.12),
            tf.keras.layers.RandomContrast(0.12),
        ],
        name="augment",
    )

    x = aug(inputs)
    x = tf.keras.applications.efficientnet.preprocess_input(x)

    base_model = tf.keras.applications.EfficientNetB0(
        include_top=False,
        weights="imagenet",
        input_shape=(img_size, img_size, 3),
    )
    base_model.trainable = False

    x = base_model(x, training=False)
    x = tf.keras.layers.GlobalAveragePooling2D()(x)
    x = tf.keras.layers.Dropout(0.35)(x)
    outputs = tf.keras.layers.Dense(1, activation="sigmoid")(x)

    model = tf.keras.Model(inputs, outputs)
    return model, base_model


def compile_model(model: tf.keras.Model, lr: float):
    model.compile(
        optimizer=tf.keras.optimizers.Adam(learning_rate=lr),
        loss="binary_crossentropy",
        metrics=[
            "accuracy",
            tf.keras.metrics.AUC(name="auc"),
            tf.keras.metrics.Precision(name="precision"),
            tf.keras.metrics.Recall(name="recall"),
        ],
    )


def main():
    args = parse_args()
    tf.keras.utils.set_random_seed(SEED)

    data_dir = Path(args.data_dir)
    if not data_dir.exists():
        raise FileNotFoundError(f"Folder not found: {data_dir.resolve()}")

    print(f"Using data folder: {data_dir.resolve()}")
    paths, labels = collect_paths_and_labels(data_dir)

    print(f"Total images: {len(paths)}")
    print(f"Cats: {np.sum(labels == 0)}")
    print(f"Dogs: {np.sum(labels == 1)}")

    (x_train, y_train), (x_val, y_val), (x_test, y_test) = split_data(paths, labels)
    print(f"Train size: {len(x_train)}")
    print(f"Val size:   {len(x_val)}")
    print(f"Test size:  {len(x_test)}")

    train_ds = make_dataset(x_train, y_train, args.img_size, args.batch_size, training=True)
    val_ds = make_dataset(x_val, y_val, args.img_size, args.batch_size, training=False)
    test_ds = make_dataset(x_test, y_test, args.img_size, args.batch_size, training=False)

    model, base_model = build_model(args.img_size)
    compile_model(model, lr=1e-3)

    callbacks = [
        tf.keras.callbacks.ModelCheckpoint(
            args.model_path,
            monitor="val_accuracy",
            mode="max",
            save_best_only=True,
            verbose=1,
        ),
        tf.keras.callbacks.EarlyStopping(
            monitor="val_loss",
            patience=4,
            restore_best_weights=True,
            verbose=1,
        ),
        tf.keras.callbacks.ReduceLROnPlateau(
            monitor="val_loss",
            factor=0.3,
            patience=2,
            min_lr=1e-7,
            verbose=1,
        ),
    ]

    print("\nStage 1/2: train classification head...")
    model.fit(
        train_ds,
        validation_data=val_ds,
        epochs=args.head_epochs,
        callbacks=callbacks,
        verbose=1,
    )

    print("\nStage 2/2: fine-tuning top layers of EfficientNet...")
    base_model.trainable = True

    # Keep most layers frozen for stable fine-tuning.
    fine_tune_from = len(base_model.layers) - 40
    for layer in base_model.layers[:fine_tune_from]:
        layer.trainable = False
    # BatchNorm layers are typically kept frozen in fine-tuning.
    for layer in base_model.layers:
        if isinstance(layer, tf.keras.layers.BatchNormalization):
            layer.trainable = False

    compile_model(model, lr=1e-5)

    model.fit(
        train_ds,
        validation_data=val_ds,
        epochs=args.head_epochs + args.finetune_epochs,
        initial_epoch=args.head_epochs,
        callbacks=callbacks,
        verbose=1,
    )

    print("\nLoading best checkpoint for final test...")
    best_model = tf.keras.models.load_model(args.model_path)
    results = best_model.evaluate(test_ds, verbose=0)

    metric_names = best_model.metrics_names
    print("\nFinal test metrics:")
    for n, v in zip(metric_names, results):
        print(f"{n}: {v:.4f}")

    print(f"\nBest model saved to: {Path(args.model_path).resolve()}")


if __name__ == "__main__":
    main()
