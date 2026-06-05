import pandas as pd
from sklearn.linear_model import LinearRegression

cols = ["timestamp", "pm1p0", "pm2p5", "pm4p0", "pm10p0",
        "humidity", "temperature", "vocIndex", "noxIndex", "co2"]

df = pd.read_csv(
    "ambient_history-10 2.csv",
    header=None,
    names=cols,
    on_bad_lines="skip",
)

df["vocIndex"] = pd.to_numeric(df["vocIndex"], errors="coerce")
df = df.dropna(subset=["vocIndex"])

voc_min = df["vocIndex"].min()
voc_max = df["vocIndex"].max()

df["presence_score"] = (df["vocIndex"] - voc_min) / (voc_max - voc_min)

X = df[["vocIndex"]]
y = df["presence_score"]

model = LinearRegression()
model.fit(X, y)

print(f"vocIndex min: {voc_min:.2f}")
print(f"vocIndex max: {voc_max:.2f}")
print(f"Coefficient:  {model.coef_[0]:.6f}")
print(f"Intercept:    {model.intercept_:.6f}")
print(f"R² score:     {model.score(X, y):.6f}")
