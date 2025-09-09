from flask import Flask, request, render_template, jsonify
import mysql.connector

app = Flask(__name__)

# Database connection function
def get_db_connection():
    return mysql.connector.connect(
        host="localhost",
        user="root",
        password="Betul123",
        database="flight_management"
    )

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/fetch_data', methods=['GET'])
def fetch_data():
    try:
        conn = get_db_connection()
        cursor = conn.cursor()

        # Fetch Plane IDs
        cursor.execute("SELECT tailNum FROM Plane")
        planes = [row[0] for row in cursor.fetchall()]

        # Fetch Route data
        cursor.execute("SELECT rid, from_airport, to_airport, distance FROM Route")
        routes = [
            {
                'rid': row[0],
                'from_airport': row[1],
                'to_airport': row[2],
                'distance': row[3]
            }
            for row in cursor.fetchall()
        ]

        # Fetch Airport codes
        cursor.execute("SELECT airport_code FROM Airport")
        airports = [row[0] for row in cursor.fetchall()]

        return jsonify({'planes': planes, 'routes': routes, 'airports': airports})
    except mysql.connector.Error as e:
        return jsonify({'error': str(e)}), 500
    finally:
        cursor.close()
        conn.close()


@app.route('/fetch_table', methods=['GET'])
def fetch_table():
    table_name = request.args.get('table')
    connection = None
    cursor = None
    data = []

    try:
        connection = get_db_connection()
        cursor = connection.cursor()

        query = f"SELECT * FROM {table_name}"
        cursor.execute(query)
        columns = [desc[0] for desc in cursor.description]  # Get column names
        rows = cursor.fetchall()

        # Format data as a list of dictionaries
        data = [dict(zip(columns, row)) for row in rows]

    except mysql.connector.Error as e:
        return jsonify({'error': f"Database error: {str(e)}"}), 500
    except Exception as e:
        return jsonify({'error': f"Unexpected error: {str(e)}"}), 500
    finally:
        if cursor:
            cursor.close()
        if connection:
            connection.close()

    return jsonify({'columns': columns, 'rows': data})

@app.route('/insert', methods=['POST'])
def insert():
    table_name = request.form['table_name']
    input_data = {key: value for key, value in request.form.items() if key != "table_name"}

    connection = None
    cursor = None
    try:
        connection = get_db_connection()
        cursor = connection.cursor()

        columns = ", ".join(input_data.keys())
        placeholders = ", ".join(["%s"] * len(input_data))
        query = f"INSERT INTO {table_name} ({columns}) VALUES ({placeholders})"
        cursor.execute(query, tuple(input_data.values()))
        connection.commit()

        # Fetch updated table data
        return jsonify({'success': f"Data successfully inserted into {table_name}!", 'table': table_name})

    except mysql.connector.Error as e:
        return jsonify({'error': f"Database error: {str(e)}"}), 500
    except Exception as e:
        return jsonify({'error': f"Unexpected error: {str(e)}"}), 500
    finally:
        if cursor:
            cursor.close()
        if connection:
            connection.close()

@app.route('/get_passenger_count', methods=['POST'])
def get_passenger_count():
    try:
        flight_id = request.form.get('flightID')
        conn = get_db_connection()
        cursor = conn.cursor()
        cursor.callproc('GetPassengerCount', [flight_id])  # Calling the stored procedure
        passenger_count = None
        for result in cursor.stored_results():
            passenger_count = result.fetchone()[0]  # Fetching the result from the stored procedure
        cursor.close()
        conn.close()
        if passenger_count is not None:
            return jsonify({'success': f'Flight ID {flight_id} has {passenger_count} passengers.'})
        else:
            return jsonify({'error': f'No data found for Flight ID {flight_id}.'})
    except Exception as e:
        return jsonify({'error': str(e)})
    
@app.route('/fetch_flights', methods=['GET'])
def fetch_flights():
    try:
        conn = get_db_connection()
        cursor = conn.cursor(dictionary=True)
        cursor.execute("SELECT fid FROM Flight")  # Fetch all Flight IDs
        flights = cursor.fetchall()
        cursor.close()
        conn.close()
        return jsonify({'flights': flights})
    except Exception as e:
        return jsonify({'error': str(e)})

@app.route('/call_procedure', methods=['POST'])
def call_stored_procedure():
    try:
        # Extract form data
        flight_id = request.form.get('fid')
        duration = request.form.get('duration')
        plane_id = request.form.get('planeNum')
        plane_type = request.form.get('planeType')
        from_airport = request.form.get('fromAirport')
        to_airport = request.form.get('toAirport')
        distance = request.form.get('distance')
        
        # Validate inputs
        if not all([flight_id, duration, plane_id, plane_type, from_airport, to_airport, distance]):
            return jsonify({"error": "All fields are required"}), 400

        # Connect to database
        connection = get_db_connection()
        cursor = connection.cursor()

        # Call stored procedure
        cursor.callproc("AddFlightWithDetails", [flight_id, duration, plane_id, plane_type, from_airport, to_airport, distance])
        connection.commit()

        return jsonify({"success": "Stored procedure executed successfully!"}), 200

    except mysql.connector.Error as err:
        return jsonify({"error": str(err)}), 500

    finally:
        if cursor:
            cursor.close()
        if connection:
            connection.close()

if __name__ == '__main__':
    app.run(debug=True, use_reloader=False)