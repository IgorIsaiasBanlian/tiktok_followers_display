function toggleButtonSwitch(e) {
  var switchButton = document.getElementById("switch");

  var toggleValue = "";
  if (switchButton.checked) {
    console.log("On!");
    toggleValue = "ON";
  } else {
    console.log("Off!");
    toggleValue = "OFF"
  }
  fetch( `/toggle`)
  .then( response => {
    console.log(response);
  } )
}

function selectEyes(playImages,FileName,setIDlist,clrIDlist)
    {
    for (index in setIDlist){
                console.log("setID",setIDlist[index]);
          var selectButton = document.getElementById(setIDlist[index]);
          selectButton.setAttribute("class","button2");
        }
    for (index in clrIDlist){
        var selectButton = document.getElementById(clrIDlist[index]);
        selectButton.setAttribute("class","button");
        }

    for (index in playImages)
        {
        console.log("playImage['FileName']",playImages[index]['FileName']);
        var deselectButton = document.getElementById(playImages[index]['FileName']);
            deselectButton.setAttribute("class","button");
        }


    selectButton = document.getElementById(FileName);
    selectButton.setAttribute("class","button2");

    console.log(FileName);
    fetch( `/selecteye`,{
          method:	"post",
                    headers:{
                    'Content-Type':'application/json',
                    },
            body:JSON.stringify({
                    'filename': FileName,'filename2': "123"
                    })
        })
  .then( response => {
    console.log(response);
  } )
}

function playcontrl(setIDlist,clrIDlist) {
//      var selectButton = document.getElementById(filename);
//      var eyebuttonlist = document.getElementById(eyebuttonlist);


      for (index in setIDlist){
                  console.log("setID",setIDlist[index]);
            var selectButton = document.getElementById(setIDlist[index]);
            selectButton.setAttribute("class","button2");
          }

        for (index in clrIDlist){
              var selectButton = document.getElementById(clrIDlist[index]);
              selectButton.setAttribute("class","button");
            }


      fetch( `/playcontrl`,{
          method:	"post",
                    headers:{
                    'Content-Type':'application/json',
                    },
            body:JSON.stringify({
                    'setIDlist': setIDlist,'clrIDlist': clrIDlist
                    })
        })
  .then( response => {
    console.log(response);
  } )
}
