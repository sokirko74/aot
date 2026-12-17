import { SynanDaemonUrl, AddCell, CreateTable } from './common.js';

function AddQuery(tr, w1, w2) {
	var l1 = w1.toLowerCase();
	var l2 = w2.toLowerCase();
    var q =  '"' + w1 + " " + w2 + '"';
	q +=  '|| "' + l1 + " " + l2 + '"';
	q +=  '|| "' + l1 + " " + w2 + '"';
	q +=  '|| "' + w1 + " " + l2 + '"';

    var link  = document.createElement('a');
    link.href = '/cgi-bin/ddc_search_cgi.py?search_text=' + q;
    link.appendChild(document.createTextNode("context"));
    var td = tr.insertCell();
    td.appendChild(link);

}

function BigramsToTable(table){
    var tbl  = CreateTable();

    var header = tbl.insertRow();
    AddCell(header, "Word1");
    AddCell(header, "Word2");
    AddCell(header, "WordFreq1");
    AddCell(header, "WordFreq2");
    AddCell(header, "BigramsFreq");
    AddCell(header, "MI");
    AddCell(header, "Контекст");

    for (var i in table) {
        var tr = tbl.insertRow();
        var b = table[i]
        AddCell(tr, b.word1);
        AddCell(tr, b.word2);
        AddCell(tr, b.wordFreq1);
        AddCell(tr, b.wordFreq2);
        AddCell(tr, b.bigramsFreq);
        AddCell(tr, b.mi);
        AddQuery(tr, b.word1, b.word2);

    }
    var holder = document.getElementById("bigramsholder")
    holder.innerHTML = '';
    holder.appendChild(tbl);
}

function bigrams_request() {
    var sortMode = document.getElementById("SortOperator").value;
    var query = document.getElementById("InputText").value;
    var minFreq = document.getElementById("MinBigramFreq").value;
    var direct = document.querySelector('input[name="BigramElement"]:checked').value == "FirstWord";

    var url = SynanDaemonUrl + "&action=bigrams&langua=Russian&sortMode=" + sortMode;
    url +=  "&query=" + query + "&minBigramsFreq=" + minFreq;
    if (direct) {
        url += "&direct=1";
    }

    fetch(url)
        .then(function(response) {
            return response.json();
        })
        .then(function(table) {
            console.log (JSON.stringify(table, null));
            BigramsToTable(table);
        })
        .catch( alert );
}
window.bigrams_request = bigrams_request


