const char MAIN_page[] PROGMEM = R"==(
<!DOCTYPE html>
<html>

<head>
  <meta name='viewport' content='width=device-width, initial-scale=1.0'>
  <style>
    body {
      padding: 10%;
      background-color: #222;
      color: #eee;
    }

    * {
      font-family: "SF Pro";
    }

    button {
      display: block;
      color: #222;
      background-color: #eee;
      padding-block: 3px;
      border: none;
      margin-bottom: 5px;
      transition: background-color 50ms linear;
    }

    button:hover {
      background-color: #51c721;
    }
  </style>
</head>

<body>
  <h1>habit tracker</h1>
  <form action='/jobSearch' method='POST'>
    <button type='submit'>Job search</button>
  </form>
  <form action='/drawing' method='POST'>
    <button type='submit'>drawing</button>
  </form>
  <form action='/reset' method='POST'>
    <button type='submit'>reset all</button>
  </form>
</body>

</html>

)==";
