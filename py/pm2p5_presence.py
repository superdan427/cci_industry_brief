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

df["pm2p5"] = pd.to_numeric(df["pm2p5"], errors="coerce")
df = df.dropna(subset=["pm2p5"])

pm_min = df["pm2p5"].min()
pm_max = df["pm2p5"].max()

df["presence_score"] = (df["pm2p5"] - pm_min) / (pm_max - pm_min)

X = df[["pm2p5"]]
y = df["presence_score"]

model = LinearRegression()
model.fit(X, y)

print(f"pm2p5 min:   {pm_min:.2f}")
print(f"pm2p5 max:   {pm_max:.2f}")
print(f"Coefficient: {model.coef_[0]:.6f}")
print(f"Intercept:   {model.intercept_:.6f}")
print(f"R² score:    {model.score(X, y):.6f}")
