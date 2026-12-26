import re
import pyodbc


sql_file_path = r"C:\Users\Shawn\OneDrive\Documents\SQL Server Management Studio 22\MissionPossibleDB.sql"

conn_str = (
    "DRIVER={ODBC Driver 18 for SQL Server};"
    r"SERVER=DESKTOP-74RPH43\SQLEXPRESS;"
    "DATABASE=master;"
    "Trusted_Connection=yes;"
    "TrustServerCertificate=yes;"
)

conn = pyodbc.connect(conn_str, autocommit=True)
cursor = conn.cursor()

with open(sql_file_path, "r", encoding="utf-8") as file:
    sql_script = file.read()

batches = re.split(r"^\s*GO\s*$", sql_script, flags=re.MULTILINE | re.IGNORECASE)

for batch in batches:
    if batch.strip():
        cursor.execute(batch)

cursor.close()
conn.close()
print("Success! MissionPossibleDB created.")
