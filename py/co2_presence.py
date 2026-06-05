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

df["co2"] = pd.to_numeric(df["co2"], errors="coerce")
df = df.dropna(subset=["co2"])

co2_min = df["co2"].min()
co2_max = df["co2"].max()

df["presence_score"] = (df["co2"] - co2_min) / (co2_max - co2_min)

X = df[["co2"]]
y = df["presence_score"]

model = LinearRegression()
model.fit(X, y)

print(f"CO2 min:     {co2_min:.2f}")
print(f"CO2 max:     {co2_max:.2f}")
print(f"Coefficient: {model.coef_[0]:.6f}")
print(f"Intercept:   {model.intercept_:.6f}")
print(f"R² score:    {model.score(X, y):.6f}")
